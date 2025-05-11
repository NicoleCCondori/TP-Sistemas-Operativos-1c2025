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
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send, PID);
    buffer_send->offset = 0;
    paquete_send->buffer = buffer_send;
    enviar_paquete(paquete_send, socket_cliente);
    eliminar_paquete(paquete_send);

    sem_post(&signal_ready_suspend); // Avisa al planificador de mediano plazo que se liberó memoria
}

void *counting_blocked_time(void *args)
{
    t_PCB *pcb = (t_PCB *)args;
    usleep(TIEMPO_SUSPENSION);

    pthread_mutex_lock(&pcb->process_mutex);
    pthread_cleanup_push((void (*)(void *))pthread_mutex_unlock, &pcb->process_mutex);
    if (pcb->status == BLOCKED)
    {
        // El proceso sigue bloqueado, por lo que hay que pasarlo a SUSP/BLOCKED
        suspend_process(pcb->PID);
        metrics_update(pcb, BLOCKED, SUSP_BLOCKED);
    }
    pthread_cleanup_pop(1);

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
    }
    else
    {
        pthread_t blocked_counting;
        pthread_create(&blocked_counting, NULL, counting_blocked_time, pcb);
        metrics_update(pcb, EXEC, BLOCKED);

        pcb->tiempo_bloqueado = time; // en principio no veo necesidad de usar mutex para esta instruccion
        pcb->IO_counting_thread = blocked_counting;
        queue_push(io_module->cola_bloqueados, pcb);
        sem_post(&io_module->signal_in_queue);
        pthread_detach(blocked_counting);
    }
}

void finalizar_proceso(t_PCB *pcb)
{                                                           // checkear
    bool exito = informar_finalizacion_a_memoria(pcb->PID); // TODO: no me queda claro si alcanza con mandar el pid (deberia enviar a memoria y esperar confirmacion)

    if (!exito)
    { // no estoy seguro que se hace en este caso (despues consultar)
        log_warning(kernel_logger, "Reintentando finalizacion del proceso PID <%d>", pcb->PID);
        finalizar_proceso(pcb);
        return;
    }

    metrics_update(pcb, pcb->status, EXIT); // cambio estado
    sem_post(&signal_ready_suspend);        // esto ya soluciona si no hay suspendidos pasa a la cola de new

    loggear_metricas_proceso(pcb);

    // destruir_pcb(pcb);  //TO DO
}

bool informar_finalizacion_a_memoria(uint32_t pid)
{
    t_paquete *paquete = crear_paquete(OP_FINALIZAR_PROC);

    agregar_uint32_a_paquete(paquete, pid);

    enviar_paquete(paquete, fd_memoria);
    eliminar_paquete(paquete);

    int confirmacion = recibir_int_mensaje(fd_memoria);
    if (confirmacion != 0)
    {

        log_info(kernel_logger, "Error: Memoria no pudo confirmar la finalizacion del proceso");
        // que hacer en este caso???
        return false;
    }
    log_info(kernel_logger, "Memoria confirma la finalizacion del proceso PID <%d>", pid);
    return true;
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
    pthread_mutex_destroy(&(pcb->process_mutex));
    free(pcb);
}
