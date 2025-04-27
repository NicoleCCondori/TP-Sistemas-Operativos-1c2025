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
        //ssize_t bytes_recibidos = recv(*socket_connection, &(op_code), SIZEOF_UINT8, MSG_WAITALL); // Esperamos
        t_paquete *paquete = recibir_paquete(*socket_connection);
        if (paquete == NULL)
        {
            //manejar desconexion
            break;
        }
        op_code = paquete->op_code;

        switch(op_code){

            case OP_IO:
                t_CPU *cpu = get_cpu_fd(*socket_connection);
                uint32_t pid = cpu->pid_actual;
                
                t_PCB * pcb = get_pcb_pid(pid);
                char *io_name = leer_string_del_buffer(paquete->buffer);
                uint32_t io_time = leer_uint_32_del_buffer(paquete->buffer);
                
                syscall_io(pcb, io_name, io_time);

                free(io_name);
                eliminar_paquete(paquete);
                break;

            case OP_INIT_PROC:
                char *path = leer_string_del_buffer(paquete->buffer);
                int size = (int) leer_uint_32_del_buffer(paquete->buffer);

                t_PCB *pcb = init_process(path, size);  

                pthread_mutex_lock(&mutex_new_list);
                list_add(new_list, pcb);
                pthread_mutex_lock(&mutex_new_list);
                sem_post(&signal_new);
                //no me queda claro como sigue por que recibir el proceso? (en init process despues de agregar a new; sem_post(&signal_new))
                
                free(path);
                eliminar_paquete(paquete);
                break;

            case OP_DUMP_MEMORY:
                t_CPU *cpu = get_cpu_fd(*socket_connection);
                uint32_t pid = cpu->pid_actual;

                //funcion que solicite a memoria dump(pendiente)
                break;

            case OP_EXIT:
                t_CPU *cpu = get_cpu_fd(*socket_connection);
                uint32_t pid = cpu->pid_actual;
            
                t_PCB * pcb = get_pcb_pid(pid);

                pthread_mutex_lock(&pcb->process_mutex);
                metrics_update(pcb, pcb->status, EXIT); // uso esto; ver de cambiar la funcion
                pthread_mutex_unlock(&pcb->process_mutex);
                //
                
                log_info(kernel_logger,"## (%d) - Finaliza el proceso", pid);

                //liberar_recursos(pcb);   agregar esta funcion si no esta en utils
                eliminar_paquete(paquete);
                break;

            default:
                //codigo desconocido ???
                break;

        }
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





t_CPU *get_cpu_fd(int fd)
{
    bool cpu_contains_fd(void *ptr)
    {
        t_CPU *aux_cpu = (t_CPU *)ptr;
        return (*(aux_cpu->dispatch_fd) == fd);
    }
    // pthread_mutex_lock(&mutex_cpu_list);
    t_CPU *aux_cpu = list_find(cpu_list, cpu_contains_fd);
    // pthread_mutex_unlock(&mutex_cpu_list);

    return aux_cpu;
}


t_PCB *get_pcb_pid(int pid)
{
    bool pcb_has_pid(void *ptr)
    {
        t_PCB *pcb = (t_PCB *)ptr;
        return (pcb->PID == pid);
    }

    pthread_mutex_lock(&mutex_exec_list);
    t_PCB *pcb_encontrado = list_find(exec_list, pcb_has_pid);
    pthread_mutex_unlock(&mutex_exec_list);

    return pcb_encontrado;
}