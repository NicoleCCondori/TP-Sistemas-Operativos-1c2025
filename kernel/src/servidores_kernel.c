#include "servidores_kernel.h"

void iniciar_servidores_kernel()
{
    pthread_t cpu_dispatch;
    pthread_t cpu_interrupt;
    pthread_t io;

    pthread_create(&cpu_dispatch, NULL, recibir_conexiones_cpu_dispatch, NULL);
    pthread_create(&cpu_interrupt, NULL, recibir_conexiones_cpu_interrupt, NULL);
    pthread_create(&io, NULL, conexiones_io, NULL);

    pthread_detach(cpu_dispatch);
    pthread_detach(cpu_interrupt);
    pthread_detach(io);

    log_trace(kernel_logger, "Los tres servidores fueron montados...");
}

void *conexiones_io()
{

    fd_kernel_io = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_IO);
    log_info(kernel_logger, "Esperando conexion de IOs...");

    op_module codigo;
    while (1)
    {
        fd_io = esperar_cliente(kernel_logger, fd_kernel_io);

        codigo = recibir_int_mensaje(fd_io);

        if (codigo != IO_MODULO)
        {
            log_error(kernel_logger, "Se esperaba HANDSHAKE y llegó otra cosa");
            continue; // vuelve al inicio del while
        }

        log_info(kernel_logger, "HANDSHAKE recibido.");

        char *nombre_io = recibir_mensaje_string(fd_io);

        if (nombre_io == NULL || strlen(nombre_io) == 0)
        {
            log_error(kernel_logger, "Error al recibir nombre IO.");
            continue;
        }

        log_info(kernel_logger, "Se conectó IO: %s", nombre_io);

        pthread_mutex_lock(&mutex_lista_ios);
        dispositivo_io_t *nueva_io = dictionary_get(io_dict, nombre_io);
        pthread_mutex_unlock(&mutex_lista_ios);
        IO_t *io_info = malloc(sizeof(IO_t));
        io_info->nombre = nombre_io;
        io_info->socket_fd = fd_io;

        if (nueva_io == NULL) // El IO no existe en sistema
        {
            nueva_io = malloc(sizeof(dispositivo_io_t));
            nueva_io->cant = 0;
            nueva_io->cola_IO_dispositivos = queue_create();
            queue_push(nueva_io->cola_IO_dispositivos, io_info);
            nueva_io->cola_bloqueados = queue_create();
            sem_init(&nueva_io->signal_in_queue, 0, 0);
            pthread_mutex_init(&nueva_io->mutex_cola, NULL); // Este no creo que sirva.
            sem_init(&nueva_io->signal_free_IO, 0, 1);
            pthread_mutex_init(&nueva_io->mutex_cant, NULL);

            uint8_t respuesta = 0; // 0 = handshake OK
            send(fd_io, &respuesta, sizeof(uint8_t), 0);

            pthread_mutex_lock(&mutex_lista_ios); // inicializar mutex
            dictionary_put(io_dict, nombre_io, nueva_io);
            pthread_mutex_unlock(&mutex_lista_ios);

            pthread_t hilo_io;
            pthread_create(&hilo_io, NULL, atender_io, nueva_io);
            nueva_io->thread = hilo_io;
            pthread_detach(hilo_io);
        }
        else
        {
            pthread_mutex_lock(&nueva_io->mutex_cola);
            queue_push(nueva_io->cola_IO_dispositivos, io_info);
            pthread_mutex_unlock(&nueva_io->mutex_cola);

            sem_post(&nueva_io->signal_free_IO);
            uint8_t respuesta = 0; // 0 = handshake OK
            send(fd_io, &respuesta, sizeof(uint8_t), 0);
        }

        pthread_mutex_lock(&nueva_io->mutex_cant);
        nueva_io->cant++;
        pthread_mutex_unlock(&nueva_io->mutex_cant);
    }
}

int connect_to_memory()
{
    // Creando conexión con memoria
    int socket_mem = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    log_info(kernel_logger, "Conectado a memoria por FD: <%d>", socket_mem);
    if (send_handshake(kernel_logger, socket_mem, "KERNEL/MEMORIA", KERNEL))
    {
        return socket_mem;
    }
    else
    {
        log_error(kernel_logger, "Error al mandar el handshake en connect_to_memory");
        return -1;
    }
}

void io_response(void *args)
{
    procesar_io *arguments = (procesar_io *)args;

    t_PCB *pcb = arguments->pcb;
    IO_t *io = arguments->io_t;
    dispositivo_io_t *io_module = arguments->dispositivo_io;

    t_buffer *buffer = buffer_create(SIZEOF_UINT32 * 2);
    uint32_t pid = pcb->PID;
    uint32_t time = pcb->tiempo_bloqueado;
    log_info(kernel_logger, "pid:%d time:%d", pid, time);
    buffer_add_uint32(buffer, pid);
    buffer_add_uint32(buffer, time);
    buffer->offset = 0;

    int direccion_io = io->socket_fd;
    enviar_buffer(buffer, direccion_io);

    uint8_t respuesta;

    int bytes_recbidos = recv(direccion_io, &respuesta, SIZEOF_UINT8, MSG_WAITALL);
    
    //pthread_mutex_lock(&pcb->process_mutex);
    //pthread_cancel(pcb->IO_counting_thread);

    if (bytes_recbidos > 0)
    {   
        pthread_mutex_lock(&pcb->process_mutex);
        pthread_cancel(pcb->IO_counting_thread);
        pthread_join(pcb->IO_counting_thread, NULL); // Espera limpieza

        pthread_mutex_lock(&io_module->mutex_cola);

        queue_push(io_module->cola_IO_dispositivos, io); // Vuelve a estar disponible el IO
        pthread_mutex_unlock(&io_module->mutex_cola);
        sem_post(&io_module->signal_free_IO);
        // pthread_cancel(pcb->IO_counting_thread);
        // pthread_join(pcb->IO_counting_thread, NULL);  // Asegura limpieza y evita carrera

        log_info(kernel_logger, "Respuesta de IO para PID <%d> con estado actual <%s>", pcb->PID, statuses[pcb->status]);

        if (pcb->status == SUSP_BLOCKED)
        {
            metrics_update(pcb, pcb->status, SUSP_READY);

            pthread_mutex_lock(&mutex_suspended_list);
            list_add(suspended_list, pcb);
            pthread_mutex_unlock(&mutex_suspended_list);

            sem_post(&signal_ready_suspend);
        }
        else
        {
            metrics_update(pcb, pcb->status, READY);
            log_info(kernel_logger, "Termina IO en estado bloqueado");
            pthread_mutex_lock(&mutex_ready_list);
            log_info(kernel_logger, "Sumo proceso PID %d a cola ready", pcb->PID);

            list_add(ready_list, pcb);
            pthread_mutex_unlock(&mutex_ready_list);

            sem_post(&signal_ready);
            // Log obligatorio
            log_info(kernel_logger, "## (<%d>) finalizó IO y pasa a READY", pcb->PID);
        }
        pthread_mutex_unlock(&pcb->process_mutex);
    }
    else
    {
        //log_error(kernel_logger, "La respuesta de IO fue rara");
        
        pthread_mutex_lock(&pcb->process_mutex);
        pthread_cancel(pcb->IO_counting_thread);
        pthread_join(pcb->IO_counting_thread, NULL);
        pthread_mutex_unlock(&pcb->process_mutex);
        // se corta la conexion ==> envio el proceso a exit - Falta implementar
        log_error(kernel_logger, "Perdida de conexion");
        //metrics_update(pcb, pcb->status, EXIT);
        finalizar_proceso(pcb);
        // cerrar el socket del IO y eliminar IO
        manejar_desconexion_io(io_module, io);
    }

    // pthread_mutex_unlock(&pcb->process_mutex);

    buffer_destroy(buffer);
    free(arguments); // REVISAR ESTO!!!

}

void *atender_io(void *arg)
{
    dispositivo_io_t *io_module = (dispositivo_io_t *)arg;

    while (1)
    {
        sem_wait(&io_module->signal_in_queue);
        sem_wait(&io_module->signal_free_IO);
        pthread_mutex_lock(&io_module->mutex_cola); // Hace falta? Debatir.
        t_PCB *pcb = queue_pop(io_module->cola_bloqueados);
        IO_t *io = queue_pop(io_module->cola_IO_dispositivos);
        pcb->io_fd = io->socket_fd;
        pthread_mutex_unlock(&io_module->mutex_cola);

        procesar_io *arguments = malloc(sizeof(procesar_io));
        arguments->pcb = pcb;
        arguments->dispositivo_io = io_module;
        arguments->io_t = io;

        pthread_t hilo_io;
        pthread_create(&hilo_io, NULL, (void *)io_response, arguments);
        pthread_detach(hilo_io);
    }

    return NULL;
}