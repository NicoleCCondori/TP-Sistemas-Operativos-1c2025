#include "kernel_cpu.h"

bool _is_free(void *element)
{
    t_CPU *cpu = (t_CPU *)element;

    return cpu->pid_actual != -1;
}

t_CPU *get_free_cpu()
{
    t_CPU *cpu = list_find(cpu_list, _is_free);

    return cpu;
}

void interrupt_process(t_PCB *pcb){
    int *fd_ = pcb->exec_info.interrupt_fd;
    uint8_t flag = 0;

    send(*fd_, &flag, SIZEOF_UINT8, 0);
    recv(*fd_, &flag, SIZEOF_UINT8, MSG_WAITALL);

    // Marcar la CPU como liberada
    t_CPU *cpu = get_cpu(pcb->exec_info.ID);
    cpu->pid_actual = -1;
    // Métricas
    temporal_stop(pcb->MT[EXEC]);
}

void assign_cpu(t_PCB *pcb)
{
    t_CPU *cpu = get_free_cpu();
    pcb->exec_info.dispatch_fd = cpu->dispatch_fd;
    pcb->exec_info.interrupt_fd = cpu->interrupt_fd;
    pcb->exec_info.ID = cpu->ID;
}

void exec(t_PCB *pcb)
{
    // Mandarle PID y PC a cpu
    uint32_t PID = pcb->PID;
    uint32_t PC = pcb->PC;
    int *fd_ = pcb->exec_info.dispatch_fd;
    // --------------------------------   Tamaño PL + Data
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * 3);

    buffer_add_uint32(buffer_send, PID);
    buffer_add_uint32(buffer_send, PC);
    buffer_send->offset = 0;

    enviar_buffer(buffer_send, *fd_);

    buffer_destroy(buffer_send);

    // Metricas
    temporal_resume(pcb->MT[EXEC]);
    pcb->ME[EXEC]++;
}

void *atender_cpu(void *arg)
{
    int *socket_connection = (int *)arg;
    uint8_t op_code;
    while (1)
    {
        recv(*socket_connection, &(op_code), SIZEOF_UINT8, MSG_WAITALL); // Esperamos
                                                                         // Lo que la CPU devuelva
        // Procesar el motivo: IO, EXIT, etc. -> hacerlo con un switch
    }

    close(*socket_connection);
    free(socket_connection);
    return NULL;
}

void *recibir_conexiones_cpu_interrupt()
{
    int server_fd = 0;
    int client_fd = 0;

    // Memoria como sv
    server_fd = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_INTERRUPT);
    while ((client_fd = esperar_cliente(kernel_logger, server_fd)) != -1)
    {
        int *fd_interrupt_connection = malloc(sizeof(client_fd));
        *fd_interrupt_connection = client_fd;

        switch (recv_handshake(kernel_logger, *fd_interrupt_connection))
        {
        case CPU_INTERRUPT:
            log_trace(kernel_logger, "Se conectó una cpu-interrupt");

            uint32_t id;
            recv(client_fd, &id, SIZEOF_UINT8, MSG_WAITALL); // Espera a recibir el id de la CPU
            t_CPU *cpu;
            //pthread_mutex_lock(&mutex_process_list);
            cpu = get_cpu(id);
            cpu->interrupt_fd = fd_interrupt_connection;
            //pthread_mutex_unlock(&mutex_process_list);
        }
    }

    return NULL;
}
