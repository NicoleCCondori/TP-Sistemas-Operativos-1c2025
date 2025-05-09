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

    op_codigo_t codigo;
    while (1)
    {
        fd_io = esperar_cliente(kernel_logger, fd_kernel_io);

        codigo = recibir_operacion(fd_io);

        if (codigo != HANDSHAKE)
        {
            log_error(kernel_logger, "Se esperaba HANDSHAKE y llegó otra cosa");
            continue; // vuelve al inicio del while
        }

        t_paquete *paquete = recibir_paquete(fd_io);
        paquete->buffer->offset = 0;

        char *nombre_io = leer_string_del_buffer(paquete->buffer);

        int modulo = leer_int_del_buffer(paquete->buffer);
        if (modulo != IO_MODULO)
        {
            log_error(kernel_logger, "El módulo no corresponde a un IO.");
            continue;
        }

        log_info(kernel_logger, "Se conectó IO: %s", nombre_io);

        dispositivo_io_t *nueva_io = dictionary_get(io_dict, nombre_io);
        IO_t *io_info = malloc(sizeof(IO_t));
        io_info->nombre = nombre_io;
        io_info->socket_fd = fd_io;

        if (nueva_io == NULL) // El IO no existe en sistema
        {
            nueva_io = malloc(sizeof(dispositivo_io_t));

            nueva_io->cola_IO_dispositivos = queue_create();
            queue_push(nueva_io->cola_IO_dispositivos, io_info);
            nueva_io->cola_bloqueados = queue_create();
            sem_init(&nueva_io->signal_in_queue, 0, 0);
            pthread_mutex_init(&nueva_io->mutex_cola, NULL); // Este no creo que sirva.
            sem_init(&nueva_io->signal_free_IO, 0, 1);

            int respuesta = 0; // 0 = handshake OK
            send(fd_io, &respuesta, sizeof(int), 0);

            pthread_mutex_lock(&mutex_lista_ios); // inicializar mutex
            list_add(dispositivos_ios_conectados, nueva_io);

            dictionary_put(io_dict, nombre_io, nueva_io);
        }
        else
        {
            queue_push(nueva_io->cola_IO_dispositivos, io_info);
            sem_post(nueva_io->signal_free_IO);
        }

        pthread_mutex_unlock(&mutex_lista_ios);

        eliminar_paquete(paquete);

        pthread_t hilo_io;
        pthread_create(&hilo_io, NULL, atender_io, nueva_io);
        pthread_detach(hilo_io);
    }
}

int connect_to_memory()
{
    // Creando conexión con memoria
    int socket_mem = crear_conexion(config_get_string_value(kernel_config, "IP_MEMORIA"), config_get_string_value(kernel_config, "PUERTO_MEMORIA"));
    log_debug(kernel_logger, "Conectado a memoria por FD: <%d>", socket_mem);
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

void *atender_io(void *arg)
{
    dispositivo_io_t *io_module = (dispositivo_io_t *)arg;

    while (1)
    {
        sem_wait(&io_module->signal_in_queue);
        pthread_mutex_lock(&io_module->mutex_cola);
        t_PCB *pcb = queue_pop(io_module->cola_bloqueados);
        pthread_mutex_unlock(&io_module->mutex_cola);

        if (pcb != NULL)
        { // si el codigo esta bien no hay razon para verificar, nunca esta de mas
            t_buffer *buffer = buffer_create(SIZEOF_UINT32 * 2);
            uint32_t pid = pcb->PID;
            uint32_t time = pcb->tiempo_bloqueado;
            buffer_add_uint32(buffer, pid);
            buffer_add_uint32(buffer, time);
            buffer->offset = 0;

            int direccion_io = io_module->socket_fd;
            enviar_buffer(buffer, direccion_io);

            int respuesta = recibir_int_mensaje(direccion_io);

            if (respuesta == -1)
            {
                // se corta la conexion ==> envio los porcesos a exit
                log_error(kernel_logger, "Perdida de conexion");
                metrics_update(pcb, pcb->status, EXIT);

                // cerrar el socket del IO y eliminar IO
                dictionary_remove(io_dict, io_module->nombre);
                pthread_mutex_lock(&io_module->mutex_cola);
                while (!queue_is_empty(io_module->cola_bloqueados))
                {
                    t_PCB *pcb_en_cola = queue_pop(io_module->cola_bloqueados);
                    if (pcb_en_cola != NULL)
                    {
                        metrics_update(pcb_en_cola, pcb_en_cola->status, EXIT);
                    }
                }
                pthread_mutex_unlock(&io_module->mutex_cola);
                queue_destroy(io_module->cola_bloqueados);
                sem_destroy(&io_module->signal_in_queue);
                close(io_module->socket_fd);
                free(io_module);

                buffer_destroy(buffer);

                pthread_exit(NULL);
            }
            if (respuesta == 0)
            {
                pthread_cancel(pcb->IO_counting_thread);
                pthread_mutex_lock(&pcb->process_mutex);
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

                    pthread_mutex_lock(&mutex_ready_list);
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
                log_error(kernel_logger, "La respuesta de IO fue rara");
            }

            buffer_destroy(buffer);
        }
    }
}