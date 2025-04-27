#include "syscall.h"
/*#include "syscall.h"

//////////////////////////////////////IO///////////////////////////////////////////////////////////

// nota: definir estructura pcb(minimo debe tener pid, pc, me, mt)

void atender_syscall_io(char *nombre_io, uint32_t tiempo_bloqueo, t_PCB *proceso)
{
    t_paquete *paquete = crear_paquete(OP_PETICION_IO);
    agregar_uint32_a_paquete(paquete, proceso->PID);
    agregar_uint32_a_paquete(paquete, tiempo_bloqueo);
    int direccion_io =  buscar_dispositivo_io(nombre_io);

    log_info(kernel_logger, "Proceso %d solicita IO '%s' por %d ms.", proceso->pid, nombre_io, tiempo_bloqueo);
    enviar_paquete(paquete, fd_io);

    queue_push(io->cola_bloqueados, proceso);
    cambiar_estado_proceso(proceso, BLOCKED); // desarrollar

    int respuesta;
    if (recv(fd_io, &respuesta, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(kernel_logger, "Error al recibir la respuesta de IO: %s", nombre_io);
        eliminar_paquete(paquete);
        return;
    }

    if (respuesta == OP_IO_COMPLETADA) {
        log_info(kernel_logger, "El IO ha completado la operación para el PID: %d", proceso->PID);
        // Aca podemos actualizar el estado del PCB si es necesario
        proceso->ME[ESTADO_BLOQUEADO]++;  // Contabilizamos que el proceso estuvo bloqueado
    } else {
        log_error(kernel_logger, "Error en la respuesta de IO: %s", nombre_io);
    }


    eliminar_paquete(paquete);
}

dispositivo_io_t *buscar_dispositivo_io(char *nombre_io)
{
    for (int i = 0; i < list_size(dispositivos_ios_conectados); i++)
    {
        dispositivo_io_t *disp_io = list_get(dispositivos_ios_conectados, i);
        if (strcmp(disp_io->nombre, nombre_io) == 0)
        {
            return disp_io;
        }
    }
    return NULL;
}
*/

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
        metrics_update(pcb, EXEC, BLOCKED);
/*      
        metrics_update(pcb, EXEC, BLOCKED);
        log_info(kernel_logger, "## (%d) - Bloqueado por IO: <%s>",pcb->PID, io_name);
        ->estos dos ultimos creo que irian aca, con el log obligatorio al bloquearse

        uint32_t time_ = (uint32_t)time;
        t_buffer *buffer = buffer_create(SIZEOF_UINT32 * 3);

        buffer_add_uint32(buffer, time_);
        buffer_add_uint32(buffer, pcb->PID);
        buffer->offset = 0;
        enviar_buffer(buffer, io_module->socket_fd);
        buffer_destroy(buffer); */
        pcb->tiempo_bloqueado = time;   //en principio no veo necesidad de usar mutex para esta instruccion
        queue_push(io_module->cola_bloqueados, pcb);
        sem_post(&io_module->signal_in_queue);
        pthread_t blocked_counting;
        pthread_create(&blocked_counting, NULL, counting_blocked_time, pcb);
        pthread_detach(blocked_counting);
    }
}


