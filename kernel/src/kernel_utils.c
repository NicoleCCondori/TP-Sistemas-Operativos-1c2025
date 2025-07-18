#include "kernel_utils.h"

char *statuses[CANT_ESTADOS] = {"NEW", "READY", "EXEC", "BLOCKED", "EXIT", "SUSP_READY", "SUSP_BLOCKED"};

char *armar_ruta_pseudocodigo(char *nombre_archivo)
{
    const char *ruta_base = "/home/utnso/revenge-of-the-cth-pruebas/";
    size_t longitud_total = strlen(ruta_base) + strlen(nombre_archivo) + 1;

    char *ruta_completa = malloc(longitud_total);
    if (ruta_completa == NULL)
    {
        perror("Fallo al reservar memoria para ruta pseudocódigo");
        exit(EXIT_FAILURE);
    }

    strcpy(ruta_completa, ruta_base);
    strcat(ruta_completa, nombre_archivo);

    return ruta_completa; // ¡Recordá liberar esto con free() cuando no lo necesites más!
}

void *recibir_conexiones_cpu_dispatch()
{
    int server_fd = 0;
    int client_fd = 0;

    server_fd = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_DISPATCH);
    while ((client_fd = esperar_cliente(kernel_logger, server_fd)) != -1)
    {
        int *client_connection = malloc(sizeof(client_fd));
        *client_connection = client_fd;

        switch (recv_handshake(kernel_logger, *client_connection))
        {
        case CPU_DISPATCH:
            log_trace(kernel_logger, "Se conectó una cpu-dispatch");

            uint32_t id;
            recv(client_fd, &id, SIZEOF_UINT8, MSG_WAITALL); // Espera a recibir el id de la CPU
            t_CPU *new_cpu = malloc(sizeof(t_CPU));
            new_cpu->ID = id;
            new_cpu->dispatch_fd = client_connection;
            new_cpu->pid_actual = -1; // La CPU se marca como disponible.
            log_debug(kernel_logger, "CPU RECIBIDA CON ID <%d>", id);
            // pthread_mutex_lock(&mutex_process_list);
            pthread_mutex_lock(&mutex_lista_cpu);
            list_add(cpu_list, new_cpu);
            pthread_mutex_unlock(&mutex_lista_cpu);

            sem_post(&signal_cpu_available);
            // pthread_mutex_unlock(&mutex_process_list);

            // Abriendo hilo para atender la CPU entrante
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_cpu, client_connection);
            pthread_detach(hilo_cpu);
        }
    }

    return NULL;
}

t_PCB *init_process(char *path, int size)
{
    t_PCB *new_pcb = malloc(sizeof(t_PCB));
    new_pcb->file_path = strdup(path);
    new_pcb->size = size;
    new_pcb->PC = 0;
    new_pcb->PID = list_size(procesos_cargados);
    log_info(kernel_logger, "## (<%d>) Se crea el proceso - Estado: NEW", new_pcb->PID);
    pthread_mutex_init(&new_pcb->process_mutex, NULL);

    for (int i = 0; i < CANT_ESTADOS; i++)
    {
        new_pcb->ME[i] = 0;
        new_pcb->MT[i] = temporal_create();
        temporal_stop(new_pcb->MT[i]);
    }

    new_pcb->prior_estimation = ESTIMACION_INICIAL;
    new_pcb->exec_time = temporal_create();
    temporal_stop(new_pcb->exec_time);

    pthread_mutex_lock(&mutex_new_list);
    list_add(procesos_cargados, new_pcb);
    new_pcb->status = NEW;
    temporal_resume(new_pcb->MT[NEW]);
    new_pcb->ME[NEW]++;
    pthread_mutex_unlock(&mutex_new_list);
    return new_pcb;
}



t_CPU *get_cpu(int PID)
{
    bool cpu_contains(void *ptr)
    {
        t_CPU *aux_cpu = (t_CPU *)ptr;
        return (aux_cpu->ID == PID);
    }

    // pthread_mutex_lock(&mutex_process_list);
    t_CPU *aux_cpu = list_find(cpu_list, cpu_contains);
    // pthread_mutex_unlock(&mutex_process_list);

    return aux_cpu;
}

/*
void init_pcb_memory(t_PCB *new_pcb)
{
    int socket_cliente = 0;
    if ((socket_cliente = connect_to_memory()) < -1)
    {
        log_error(kernel_logger, "Fallo al conectar el kernel con memoria al crear proceso");
        abort();
    }
    char *file_path = new_pcb->file_path;
    log_debug(kernel_logger, "EL SOCKET CON MEMORIA ES: <%d>", socket_cliente);
    t_paquete *paquete_send = crear_paquete(OP_INIT_PROC);
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * 3 + strlen(file_path) + 1);
    buffer_add_uint32(buffer_send, (uint32_t)new_pcb->PID);
    buffer_add_uint32(buffer_send, (uint32_t)new_pcb->size);
    buffer_add_string(buffer_send, file_path);
    buffer_send->offset = 0;

    paquete_send->buffer = buffer_send;
    enviar_paquete(paquete_send, socket_cliente);
    eliminar_paquete(paquete_send);

    // Se espera la respuesta positiva de memoria para poder mandarlo a la cola de READY.
    int res = 0;
    recv(socket_cliente, &res, SIZEOF_UINT32, MSG_WAITALL);

    if (res == SUCCESS)
    {
        pthread_mutex_lock(&mutex_ready_list);
        list_add(ready_list, new_pcb);
        pthread_mutex_unlock(&mutex_ready_list);
        sem_post(&signal_ready);
        sem_post(&signal_ready_suspend); // Signal para que se siga intentando crear procesos hasta que no haya más lugar.
        // Enviar el proceso a la cola READY.
        switch (new_pcb->status)
        {
        case NEW:
            metrics_update(new_pcb, NEW, READY);
            break;
        case SUSP_READY:
            metrics_update(new_pcb, SUSP_READY, READY);
            break;
        default:
            break;
        }
    }
    else
    {
        // No pongo mutex porque el algoritmo de largo y mediano plazo ya los hizo.
        switch (new_pcb->status)
        {
        case NEW:
            list_add_in_index(new_list, 0, new_pcb);
            break;
        case SUSP_READY:
            list_add_in_index(suspended_list, 0, new_pcb);
            break;
        default:
            break;
        }
        log_trace(kernel_logger, "Proceso no pudo ser creado y se lo envió a la cola NEW");
    }
    close(socket_cliente);
}
*/

//modifico para contemplar la suspension de procesos(son instrucciones distintas en memoria)
void init_pcb_memory(t_PCB *new_pcb)
{
    int socket_cliente = 0;
    if ((socket_cliente = connect_to_memory()) < -1)
    {
        log_error(kernel_logger, "Fallo al conectar el kernel con memoria al crear proceso");
        abort();
    }

    t_paquete *paquete_send;
    t_buffer *buffer_send; 
    if(new_pcb->status == NEW){
        log_info(kernel_logger, "pcb a enviar a memoria -> PID:%d - size:%d - path:%s", new_pcb->PID,new_pcb->size,new_pcb->file_path);

        char *file_path = new_pcb->file_path;
        log_debug(kernel_logger, "EL SOCKET CON MEMORIA ES: <%d>", socket_cliente);
        paquete_send = crear_paquete(OP_INIT_PROC);
        buffer_send = buffer_create(SIZEOF_UINT32 * 3 + strlen(file_path) + 1);
        buffer_add_uint32(buffer_send, (uint32_t)new_pcb->PID);
        buffer_add_uint32(buffer_send, (uint32_t)new_pcb->size);
        buffer_add_string(buffer_send, file_path);
        buffer_send->offset = 0;
    }else if(new_pcb->status ==SUSP_READY){
        paquete_send = crear_paquete(OP_DESUSPENDER_PROC);
        buffer_send = buffer_create(SIZEOF_UINT32);
        buffer_add_uint32(buffer_send, (uint32_t)new_pcb->PID);
        buffer_send->offset = 0;
    }else{
        log_error(kernel_logger, "Estado inválido en init_pcb_memory");
        close(socket_cliente);
        return;
    }

    paquete_send->buffer = buffer_send;
    
    //enviar_paquete(paquete_send, socket_cliente);
    send(socket_cliente, &(paquete_send->op_code), sizeof(uint8_t), 0);
    send(socket_cliente, &(paquete_send->buffer->size), sizeof(uint32_t), 0);
    send(socket_cliente, paquete_send->buffer->stream, paquete_send->buffer->size, 0);
    
    eliminar_paquete(paquete_send);

    // Se espera la respuesta positiva de memoria para poder mandarlo a la cola de READY.
    int res = 0;
    recv(socket_cliente, &res, SIZEOF_UINT32, MSG_WAITALL);

    if (res == SUCCESS)
    {
        pthread_mutex_lock(&mutex_ready_list);
        list_add(ready_list, new_pcb);
        pthread_mutex_unlock(&mutex_ready_list);
        metrics_update(new_pcb, new_pcb->status, READY);
        sem_post(&signal_ready);
        
        if (list_size(suspended_list) == 0 && list_size(new_list) > 0){
            sem_post(&signal_new);
        }
        //sem_post(&signal_ready_suspend); // Signal para que se siga intentando crear procesos hasta que no haya más lugar.
        // Enviar el proceso a la cola READY.
        //logueo metricas
    }
    else
    {
        // No pongo mutex porque el algoritmo de largo y mediano plazo ya los hizo.
        switch (new_pcb->status)
        {
        case NEW:
            log_info(kernel_logger,"fallo al iniciar, incorporo a ready");    
            list_add_in_index(new_list, 0, new_pcb);
            log_info(kernel_logger,"Elementos en ready: %d", list_size(new_list));    

            break;
        case SUSP_READY:
            list_add_in_index(suspended_list, 0, new_pcb);
            break;
        default:
            break;
        }
        log_trace(kernel_logger, "Proceso PID %d no aceptado por Memoria. Reintentará más tarde desde su cola original.", new_pcb->PID);

    }
    close(socket_cliente);
}

void metrics_update(t_PCB *pcb, estado_proceso_t THEN, estado_proceso_t NOW)
{
    temporal_stop(pcb->MT[THEN]);
    pcb->status = NOW;
    if (THEN == EXEC)
    {
        temporal_stop(pcb->exec_time);
        pcb->last_exec_time = temporal_gettime(pcb->exec_time); // Lo que realmente ejecutó en CPU la ráfaga anterior
        pcb->prior_estimation = estimate(pcb);                  // Se actualiza su previa estimación.
        temporal_destroy(pcb->exec_time);
        pcb->exec_time = temporal_create();
        temporal_stop(pcb->exec_time); // Para devolver su tiempo de ejecución a 0
    }
    if (NOW != EXIT)
    {
        pcb->ME[NOW]++;
        temporal_resume(pcb->MT[NOW]);
    }

    log_info(kernel_logger, "## (<%d>) Pasa del estado <%s> al estado <%s>", pcb->PID, statuses[THEN], statuses[NOW]);
}

int estimate(t_PCB *pcb)
{    
    double estimacion = ESTIMACION_INICIAL;
    // Falta la primera estimación en el enunciado
    int cant_exec = pcb->ME[EXEC];
    if (cant_exec > 0)
    {
        estimacion = ALFA * pcb->last_exec_time +(1.0 - ALFA) * pcb->prior_estimation;
        //return (ALFA * pcb->last_exec_time + (1 - ALFA) * pcb->prior_estimation) - temporal_gettime(pcb->exec_time);
        return (int) estimacion;
    }
    /*if (cant_exec == 1)
    {
        return ESTIMACION_INICIAL - temporal_gettime(pcb->exec_time);
    }*/
    if (cant_exec == 0)
    {
        return (int) estimacion;
    }
    // Nunca tendría que llegar acá, pero para que saque el warning...
    return 0;
}

void manejar_desconexion_io(dispositivo_io_t *io_module, IO_t *io)
{
    close(io->socket_fd);
    pthread_mutex_lock(&io_module->mutex_cant);
    io_module->cant--;
    //int queda_vacio = (io_module->cant==0);
    pthread_mutex_unlock(&io_module->mutex_cant);
    
    if (io_module->cant==0)
    {
        pthread_mutex_lock(&mutex_lista_ios);
        dictionary_remove(io_dict, io->nombre);
        pthread_mutex_unlock(&mutex_lista_ios);
        // No quedan más dispositovos de IO, libero todo.

        pthread_mutex_lock(&io_module->mutex_cola);
        while (!queue_is_empty(io_module->cola_bloqueados))
        {
            t_PCB *pcb_en_cola = queue_pop(io_module->cola_bloqueados);
            if (pcb_en_cola != NULL)
            {   
                pthread_cancel(pcb_en_cola->IO_counting_thread);
                pthread_join(pcb_en_cola->IO_counting_thread, NULL);

                //metrics_update(pcb_en_cola, pcb_en_cola->status, EXIT);
                finalizar_proceso(pcb_en_cola);
            }
        }
        pthread_mutex_unlock(&io_module->mutex_cola);

        queue_destroy(io_module->cola_bloqueados);
        pthread_cancel(io_module->thread);
        free(io_module);
    }
    free(io);
}