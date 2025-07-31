#include "syscall.h"

void suspend_process(uint32_t PID)
{
    int socket_cliente = 0;
    if ((socket_cliente = connect_to_memory()) == -1)
    {
        log_error(kernel_logger, "Fallo al conectarse para mandar suspender proceso");
        abort();
    }
    t_paquete *paquete_send = crear_paquete(OP_SUSPENDER_PROC);
    free(paquete_send->buffer);
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32);
    buffer_add_uint32(buffer_send, PID);
    buffer_send->offset = 0;
    paquete_send->buffer = buffer_send;
    send(socket_cliente,&(paquete_send->op_code),sizeof(uint8_t),0);
    send(socket_cliente,&(paquete_send->buffer->size),sizeof(uint32_t),0);
    send(socket_cliente,paquete_send->buffer->stream,paquete_send->buffer->size,0);
    

    uint8_t res = SUCCESS;
    
    recv(socket_cliente, &res, SIZEOF_UINT8, MSG_WAITALL);

    if (res == SUCCESS)
    {
        log_info(kernel_logger, "Memoria confirma suspensión exitosa del proceso PID <%d>", PID);
    }
    else
    {
        log_warning(kernel_logger, "Memoria NO pudo suspender el proceso PID <%d>", PID);
        // Según cómo manejes esto, podrías reintentar o abortar
    }

    close(socket_cliente);
    eliminar_paquete(paquete_send);

    sem_post(&signal_ready_suspend); // Avisa al planificador de mediano plazo que se liberó memoria
}

void *counting_blocked_time(void *args)
{
    t_PCB *pcb = (t_PCB *)args;

    usleep(TIEMPO_SUSPENSION*1000);

    int old_state;
    //pthread_testcancel();
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old_state);
    pthread_mutex_lock(&pcb->process_mutex);
    
    if (pcb->status == BLOCKED)
    {
        // El proceso sigue bloqueado, por lo que hay que pasarlo a SUSP/BLOCKED
        metrics_update(pcb, BLOCKED, SUSP_BLOCKED);
        suspend_process(pcb->PID);
    }

    if (pcb->status != BLOCKED) {
        log_debug(kernel_logger, "Timer expiró pero el proceso <%d> ya no está en BLOCKED.", pcb->PID);
    }
    pthread_mutex_unlock(&pcb->process_mutex);

    pthread_setcancelstate(old_state, NULL);
    return NULL;
}

bool _lesser_processes(void *a, void *b)
{
    dispositivo_io_t *io_a = (dispositivo_io_t *)a;
    dispositivo_io_t *io_b = (dispositivo_io_t *)b;

    return queue_size(io_a->cola_bloqueados) < queue_size(io_b->cola_bloqueados);
}

void syscall_io(t_PCB *pcb, char *io_name, uint32_t time)
{
    // nota: se podria agregar el log de cambio de estado en esta funcion
    //  Buscar el IO solicitado
    dispositivo_io_t *io_module = NULL;
    pthread_mutex_lock(&mutex_lista_ios);
    io_module = dictionary_get(io_dict, io_name);
    pthread_mutex_unlock(&mutex_lista_ios);

    if (io_module == NULL)
    {
        finalizar_proceso(pcb);
        sem_post(&signal_ready_suspend);
        return;
    }

    pthread_mutex_lock(&pcb->process_mutex);

    pcb->tiempo_bloqueado = time;

    // Crear y guardar el hilo que va a contar el tiempo bloqueado
    pthread_t blocked_counting;
    pthread_create(&blocked_counting, NULL, counting_blocked_time, pcb);
    pcb->IO_counting_thread = blocked_counting;
    log_debug(kernel_logger, "CREO HILO CONTADOR");
    pthread_mutex_unlock(&pcb->process_mutex);

    pthread_mutex_lock(&io_module->mutex_cola);
    queue_push(io_module->cola_bloqueados, pcb);
    pthread_mutex_unlock(&io_module->mutex_cola);

    sem_post(&io_module->signal_in_queue);
    //pthread_detach(blocked_counting);
    
}

void finalizar_proceso(t_PCB *pcb)
{                         

    int socket_memoria = connect_to_memory();
    if (socket_memoria == -1)
    {
        log_error(kernel_logger, "Fallo al conectarse para finalizar proceso PID <%d>", pcb->PID);
        abort(); // o manejar de otro modo si querés evitar abort
    }


    t_paquete *paquete = crear_paquete(OP_FINALIZAR_PROC);
    t_buffer *buffer = buffer_create(SIZEOF_UINT32);
    free(paquete->buffer);
    buffer_add_uint32(buffer, pcb->PID);
    buffer->offset = 0;
    paquete->buffer = buffer;  
    //enviar_paquete(paquete, socket_memoria);
    send(socket_memoria, &(paquete->op_code), sizeof(uint8_t), 0);
    send(socket_memoria, &(paquete->buffer->size), sizeof(uint32_t), 0);
    send(socket_memoria, paquete->buffer->stream, paquete->buffer->size, 0);
    eliminar_paquete(paquete);
    log_debug(kernel_logger,"se envia a memoria finalizar proceso PID: %d", pcb->PID);

    uint8_t res; 
    recv(socket_memoria, &res, SIZEOF_UINT8, MSG_WAITALL);

    log_debug(kernel_logger,"se recibe repsuesta: %d", res);
    
   
    if (res != SUCCESS)
    { // no estoy seguro que se hace en este caso (por ahora reintento)
        log_warning(kernel_logger, "Reintentando finalizacion del proceso PID <%d>", pcb->PID);
        finalizar_proceso(pcb);
        sem_post(&signal_ready_suspend);
        return;
    }else
    {
        log_debug(kernel_logger, "Memoria confirmó la finalización del proceso PID <%d>", pcb->PID);
    }
    pthread_mutex_lock(&pcb->process_mutex);
    metrics_update(pcb, pcb->status, EXIT); // cambio estado
    pthread_mutex_unlock(&pcb->process_mutex);
    //sem_post(&signal_ready_suspend);        // esto ya soluciona si no hay suspendidos pasa a la cola de new

    log_info(kernel_logger, "## (<%d>) - Finaliza el proceso", pcb->PID);


    loggear_metricas_proceso(pcb);

    destruir_pcb(pcb);
}

void dump_memory(t_PCB* pcb){

    //pthread_mutex_lock(&pcb->process_mutex);
    //metrics_update(pcb, EXEC, BLOCKED);

    // Crear y guardar el hilo que va a contar el tiempo bloqueado
    pthread_t blocked_counting;
    pthread_create(&blocked_counting, NULL, counting_blocked_time, pcb);
    pcb->IO_counting_thread = blocked_counting;

    //pthread_mutex_unlock(&pcb->process_mutex);
    //sem_post(&signal_ready);

    int socket_memoria = 0;

    if((socket_memoria = connect_to_memory()) < -1){
        log_error(kernel_logger, "Fallo al conectarse a Memoria para hacer Dump del PID <%d>", pcb->PID);
        abort();
    }

    t_paquete *paquete = crear_paquete(OP_DUMP_MEMORY);
    free(paquete->buffer);
    t_buffer *buffer = buffer_create(SIZEOF_UINT32);
    buffer_add_uint32(buffer, pcb->PID);
    buffer->offset = 0;
    paquete->buffer = buffer;
    log_debug(kernel_logger, "PID A ENVIAR : %d", pcb->PID);
    //enviar_paquete(paquete, socket_memoria);
    send(socket_memoria,&(paquete->op_code),sizeof(uint8_t),0);
    send(socket_memoria,&(paquete->buffer->size),sizeof(uint32_t),0);
    send(socket_memoria,paquete->buffer->stream,paquete->buffer->size,0);
    eliminar_paquete(paquete);

    uint8_t resultado;
    if (recv(socket_memoria, &resultado, sizeof(uint8_t), MSG_WAITALL) == -1)
    {   
        pthread_mutex_lock(&pcb->process_mutex);
        pthread_cancel(pcb->IO_counting_thread);
        pthread_join(pcb->IO_counting_thread, NULL);
        pthread_mutex_unlock(&pcb->process_mutex);
        log_error(kernel_logger, "Fallo en la respuesta de Dump del PID <%d>. Finalizando proceso.", pcb->PID);
        finalizar_proceso(pcb);
        sem_post(&signal_ready_suspend);
        return;
    }

    if (resultado == SUCCESS)
    {
        pthread_mutex_lock(&pcb->process_mutex);
        pthread_cancel(pcb->IO_counting_thread);
        pthread_join(pcb->IO_counting_thread, NULL); // Espera limpieza

        log_info(kernel_logger, "## PID <%d>: Memory Dump finalizado correctamente", pcb->PID);
        
        if(pcb->status == BLOCKED){
            
            metrics_update(pcb, BLOCKED, READY);
            pthread_mutex_unlock(&pcb->process_mutex);

            pthread_mutex_lock(&mutex_ready_list);
            list_add(ready_list, pcb);
            pthread_mutex_unlock(&mutex_ready_list);
            sem_post(&signal_ready);

        }else if (pcb->status ==SUSP_BLOCKED){

            metrics_update(pcb, SUSP_BLOCKED, SUSP_READY);
            pthread_mutex_unlock(&pcb->process_mutex);

            pthread_mutex_lock(&mutex_suspended_list);
            list_add(suspended_list, pcb);
            pthread_mutex_unlock(&mutex_suspended_list);

            sem_post(&signal_ready_suspend);
        }else {
            log_warning(kernel_logger, "Dump finalizado pero el estado del proceso <%d> no era BLOQUEADO ni SUSP_BLOCKED", pcb->PID);
            pthread_mutex_unlock(&pcb->process_mutex);

        }
        //pthread_mutex_unlock(&pcb->process_mutex);

    }
    else
    {
        log_error(kernel_logger, "Dump fallido para PID <%d>. Finalizando proceso.", pcb->PID);
        finalizar_proceso(pcb);
        sem_post(&signal_ready_suspend);
    }

    close(socket_memoria);
}

void loggear_metricas_proceso(t_PCB *pcb)
{
    char *linea = string_new();
    string_append_with_format(&linea, "## (<%d>) - Métricas de estado: ", pcb->PID);
    for (int i = 0; i < CANT_ESTADOS; i++)
    {
        temporal_stop(pcb->MT[i]);

        double tiempo_segundos = (double)temporal_gettime(pcb->MT[i]) / 1000.0;

        string_append_with_format(&linea, "%s (%d) (%.3f)", statuses[i], pcb->ME[i], tiempo_segundos);
        if (i < CANT_ESTADOS - 1)
        {
            string_append(&linea, ", ");
        }
    }

    log_info(kernel_logger, "%s", linea);
    free(linea);
}

void destruir_pcb(t_PCB *pcb)
{

    free(pcb->file_path);
    for (int i = 0; i < CANT_ESTADOS; i++)
    {
        temporal_destroy(pcb->MT[i]);
    }
    temporal_destroy(pcb->exec_time);
    pthread_mutex_destroy(&(pcb->process_mutex));
    list_remove_element(procesos_cargados, pcb);
    free(pcb);
    pcb = NULL;
}
