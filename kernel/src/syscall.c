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

    sem_post(&signal_ready_suspend);
}

void *counting_blocked_time(void *args)
{
    t_PCB *pcb = (t_PCB *)args;
    usleep(TIEMPO_SUSPENSION);
    pthread_mutex_lock(&pcb->process_mutex);
    if (pcb->status == BLOCKED)
    {
        // El proceso sigue bloqueado, por lo que hay que pasarlo a SUSP/BLOCKED
        suspend_process(pcb->PID);
        metrics_update(pcb, BLOCKED, SUSP_BLOCKED);
    }
    pthread_mutex_unlock(&pcb->process_mutex);

    return NULL;
}

void syscall_io(t_PCB *pcb, char *io_name, uint32_t time)
{
    //nota: se podria agregar el log de cambio de estado en esta funcion
    // Buscar el IO solicitado
    dispositivo_io_t *io_module = NULL;
    if ((io_module = dictionary_get(io_dict, io_name)) == NULL)
    {
        // No se encontró la IO, el proceso se termina
    }
    else
    {   
        pthread_t blocked_counting;
        pthread_create(&blocked_counting, NULL, counting_blocked_time, pcb);
        metrics_update(pcb, EXEC, BLOCKED);
        pcb->tiempo_bloqueado = time;   //en principio no veo necesidad de usar mutex para esta instruccion
        pcb->IO_counting_thread = blocked_counting;
        queue_push(io_module->cola_bloqueados, pcb);
        sem_post(&io_module->signal_in_queue);
        pthread_detach(blocked_counting);
    }
}


