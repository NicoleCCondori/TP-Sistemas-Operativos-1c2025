#include "kernel_cpu.h"
t_PCB* pcb_objetivo = NULL;

t_CPU *get_free_cpu()
{
    bool _is_free(void *element)
    {
        t_CPU *cpu = (t_CPU *)element;
        return cpu->pid_actual == -1;
    }

    t_CPU *cpu = list_find(cpu_list, _is_free);

    return cpu;
}

void assign_cpu(t_PCB *PCB, t_CPU *CPU)
{
    PCB->exec_info.dispatch_fd = CPU->dispatch_fd;
    PCB->exec_info.interrupt_fd = CPU->interrupt_fd;
    PCB->exec_info.ID = CPU->ID;
    CPU->pid_actual = PCB->PID;
    CPU->interrupt = false;
    exec(PCB);
}

bool _misma_pid(void* elem) {
    t_PCB* pcb_lista = (t_PCB*) elem;
    return pcb_lista->PID == pcb_objetivo->PID;  // `pcb` es el que querés sacar
}

void interrupt_process(t_PCB *pcb, t_PCB *pcb_max_time_exec)
{
    int *fd_ = pcb_max_time_exec->exec_info.interrupt_fd;
    uint8_t flag = 0;
    //uint32_t latest_pc = 0;

    //pthread_mutex_lock(&mutex_lista_cpu);
    t_CPU *CPU = get_cpu(pcb_max_time_exec->exec_info.ID);
    CPU->pid_siguiente= pcb->PID;
    //pcb_objetivo = pcb;
    //t_PCB *eliminado = list_remove_by_condition(ready_list, _misma_pid);
    //pthread_mutex_unlock(&mutex_lista_cpu);

    send(*fd_, &flag, SIZEOF_UINT8, 0);                                    // Mando la interrupción.
    log_trace(kernel_logger, "EL PROCESO <%d> MANDA INTERRUPCION", pcb->PID);
    
}

void assign_free_cpu(t_PCB *pcb)
{
    pthread_mutex_lock(&mutex_lista_cpu);
    t_CPU *cpu = get_free_cpu();
    if (cpu == NULL)
    {
        pthread_mutex_unlock(&mutex_lista_cpu);
        return;
    }

    pcb->exec_info.dispatch_fd = cpu->dispatch_fd;
    pcb->exec_info.interrupt_fd = cpu->interrupt_fd;
    pcb->exec_info.ID = cpu->ID;
    cpu->pid_actual = pcb->PID;
    pthread_mutex_unlock(&mutex_lista_cpu);
}

void exec(t_PCB *pcb)
{
    // Mandarle PID a cpu
    uint32_t PID = pcb->PID;
    uint32_t PC = pcb->PC;
    log_info(kernel_logger, "PC a enviar: %d", PC);
    int *fd_ = pcb->exec_info.dispatch_fd;

    t_buffer *buffer = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer, PID);
    buffer_add_uint32(buffer, PC);
    buffer->offset = 0;
    // Enviar buffer al CPU
    log_info(kernel_logger, "se envia a cpu proceso: PID:%d - PC:%d", PID, PC);

    enviar_buffer(buffer, *fd_);

    eliminar_buffer(buffer);

    // send(*fd_, &PID, SIZEOF_UINT32, 0);
    metrics_update(pcb, pcb->status, EXEC);

    // temporal_resume(pcb->exec_time);
}

void *atender_cpu(void *arg)
{
    int *socket_connection = (int *)arg;
    // uint8_t op_code; // seria bueno poner uint8 en las operaciones, para asegurar recibir el mismo tipo

    while (1)
    {
        t_paquete *paquete = malloc(sizeof(t_paquete));
        paquete->buffer = malloc(sizeof(t_buffer));
        // Se recibe el código
        recv(*socket_connection, &(paquete->op_code), sizeof(uint8_t), MSG_WAITALL);
        log_info(kernel_logger, "Recibo operacion: %d", paquete->op_code);

        recv(*socket_connection, &(paquete->buffer->size), sizeof(uint32_t), MSG_WAITALL);

        paquete->buffer->stream = malloc(paquete->buffer->size);
        recv(*socket_connection, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

        paquete->buffer->offset = 0;

        t_CPU *cpu = NULL;
        t_PCB *pcb = NULL;
        uint32_t pid = 0;
        uint32_t pc = 0;
        uint32_t size;

        switch (paquete->op_code)
        {

        case OP_IO:
            pid = buffer_read_uint32(paquete->buffer);
            pc = buffer_read_uint32(paquete->buffer);
            char *io_name = buffer_read_string(paquete->buffer, &size);
            uint32_t io_time = buffer_read_uint32(paquete->buffer);

            // log_info(kernel_logger,"Recibido: PID:%d - PC:%d - IO:%s - time:%d", pid, pc, io_name, io_time);
            pcb = get_pcb_pid(pid);
            if(pcb == NULL){
                log_error(kernel_logger,"El PCB <%d> DE OP_IO dio null", pid);
                abort();
            }
            pcb->PC = pc;
            // interrupt_process(pcb);
            cpu = get_cpu_fd(*socket_connection);

            log_info(kernel_logger, "cpu : id-%d", cpu->ID);

            // syscall_io(pcb, io_name, io_time);
            pthread_mutex_lock(&pcb->process_mutex);
            metrics_update(pcb, EXEC, BLOCKED);
            pthread_mutex_unlock(&pcb->process_mutex);

            // 2. Lo sacás de exec_list
            pthread_mutex_lock(&mutex_exec_list);
            list_remove_element(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);

            pthread_mutex_lock(&mutex_ready_list);
            pthread_mutex_lock(&mutex_lista_cpu);
            if (short_algorythm == SRT)
            {
                cpu->pid_actual = -1;
                if(cpu->pid_siguiente !=-1){
                    t_PCB * pcb_int = get_pcb_pid(cpu->pid_siguiente);
                    list_add(ready_list, pcb_int);
                    cpu->pid_siguiente = -1;
                }           
                sem_post(&signal_ready); // Despierta al planificador para analizar si se debe interrumpir
            }
            else
            {
                cpu->pid_actual = -1;

                sem_post(&signal_cpu_available); // Solo interesa si hay CPU libre
            }
            pthread_mutex_unlock(&mutex_ready_list);
            pthread_mutex_unlock(&mutex_lista_cpu);

            // sem_post(&signal_ready);

            syscall_io(pcb, io_name, io_time);

            // sem_post(&signal_ready);

            free(io_name);
            break;

        case OP_INIT_PROC:
            size = buffer_read_uint32(paquete->buffer);
            uint32_t longitud;
            char *file_name = buffer_read_string(paquete->buffer, &longitud);
            // char *path_absoluto = armar_ruta_pseudocodigo(file_name);
            // log_info(kernel_logger, "RECIBIDO -> path:%s - size:%d", file_name, size);
            pcb = init_process(file_name, size);
            
            pthread_mutex_lock(&mutex_new_list);
            list_add(new_list, pcb);
            if (strcmp(ALGORITMO_LARGO_PLAZO, "FIFO") == 0)
            {
                if (list_size(new_list) == 1)
                {
                    sem_post(&signal_new); // Solo si es el primero
                }
            }
            else
            {
                sem_post(&signal_new); // PMCP: siempre
            }
            pthread_mutex_unlock(&mutex_new_list);

            uint8_t res = SUCCESS;
            send(*socket_connection, &res, sizeof(uint8_t), 0);
            
            free(file_name);
            // sem_post(&signal_new);
            //  no me queda claro como sigue por que recibir el proceso? (en init process despues de agregar a new; sem_post(&signal_new))
            break;

        case OP_DUMP_MEMORY:
            pid = buffer_read_uint32(paquete->buffer);
            pc = buffer_read_uint32(paquete->buffer);

            pcb = get_pcb_pid(pid);
            pcb->PC = pc;

            cpu = get_cpu_fd(*socket_connection);

            pthread_mutex_lock(&pcb->process_mutex);
            metrics_update(pcb, EXEC, BLOCKED);
            pthread_mutex_unlock(&pcb->process_mutex);

            // 2. Lo sacás de exec_list
            pthread_mutex_lock(&mutex_exec_list);
            list_remove_element(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);
            
            pthread_mutex_lock(&mutex_ready_list);
            pthread_mutex_lock(&mutex_lista_cpu);
            if (short_algorythm == SRT)
            {
                cpu->pid_actual = -1;
                if(cpu->pid_siguiente !=-1){
                    t_PCB * pcb_int = get_pcb_pid(cpu->pid_siguiente);
                    list_add(ready_list, pcb_int);
                    cpu->pid_siguiente = -1;
                }           
                sem_post(&signal_ready); // Despierta al planificador para analizar si se debe interrumpir
            }
            else
            {
                cpu->pid_actual = -1;

                sem_post(&signal_cpu_available); // Solo interesa si hay CPU libre
            }
            pthread_mutex_unlock(&mutex_ready_list);
            pthread_mutex_unlock(&mutex_lista_cpu);

            // funcion que solicite a memoria dump(pendiente)
            dump_memory(pcb);
            break;

        case OP_EXIT:
            pid = buffer_read_uint32(paquete->buffer);
            pc = buffer_read_uint32(paquete->buffer);
            pcb = get_pcb_pid(pid);
            pcb->PC = pc;
            log_info(kernel_logger, "pcb a exit -> PID:%d - size:%d - path:%s", pcb->PID, pcb->size, pcb->file_path);

            cpu = get_cpu_fd(*socket_connection);

            //pthread_mutex_lock(&pcb->process_mutex);
            //metrics_update(pcb, EXEC, EXIT);
            //pthread_mutex_unlock(&pcb->process_mutex);

            pthread_mutex_lock(&mutex_exec_list);
            list_remove_element(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);

            pthread_mutex_lock(&mutex_ready_list);
            pthread_mutex_lock(&mutex_lista_cpu);
            if (short_algorythm == SRT)
            {
                cpu->pid_actual = -1;
                if(cpu->pid_siguiente !=-1){
                    t_PCB * pcb_int = get_pcb_pid(cpu->pid_siguiente);
                    list_add(ready_list, pcb_int);
                    cpu->pid_siguiente = -1;
                }           
                sem_post(&signal_ready); // Despierta al planificador para analizar si se debe interrumpir
            }
            else
            {
                cpu->pid_actual = -1;

                sem_post(&signal_cpu_available); // Solo interesa si hay CPU libre
            }
            pthread_mutex_unlock(&mutex_ready_list);
            pthread_mutex_unlock(&mutex_lista_cpu);


            finalizar_proceso(pcb);

            sem_post(&signal_ready_suspend); // hay mas espacio en memoria
            log_info(kernel_logger, "## (%d) - Finaliza el proceso", pid);

            // liberar_recursos(pcb);   agregar esta funcion si no esta en utils
            break;
        case OP_RESPUESTA_INTERRUPCION:
            log_info(kernel_logger,"ingreso a atender opcode");
            pid = buffer_read_uint32(paquete->buffer);
            pc = buffer_read_uint32(paquete->buffer);
            log_info(kernel_logger,"leo pid: %d- pc:%d",pid,pc);

            pcb = get_pcb_pid(pid);
            pcb->PC = pc;
            
            pthread_mutex_lock(&pcb->process_mutex);
            metrics_update(pcb, EXEC, READY);
            pthread_mutex_unlock(&pcb->process_mutex);

            cpu = get_cpu_fd(*socket_connection);

            t_PCB *pcb_a_ejecutar=get_pcb_pid(cpu->pid_siguiente);

            pthread_mutex_lock(&mutex_ready_list);
            log_trace(kernel_logger,"PROCESO ELEGIDO POR INTERRUPCION: %d", pcb_a_ejecutar->PID);
            
            pthread_mutex_lock(&mutex_exec_list);
            list_add(exec_list, pcb_a_ejecutar);

            pthread_mutex_lock(&mutex_lista_cpu);
            pcb_a_ejecutar->exec_info.dispatch_fd = cpu->dispatch_fd;
            pcb_a_ejecutar->exec_info.interrupt_fd = cpu->interrupt_fd;
            pcb_a_ejecutar->exec_info.ID = cpu->ID;
            cpu->pid_actual = pcb_a_ejecutar->PID;
            cpu->pid_siguiente = -1;
            pthread_mutex_unlock(&mutex_lista_cpu);

            exec(pcb_a_ejecutar);

            list_remove_element(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);

            list_add(ready_list, pcb);
            pthread_mutex_unlock(&mutex_ready_list);

            


            //el mutex ya se activo en la interrupcion
            
            //log_info(kernel_logger, "cpu a desbloquear: %d",cpu->ID);
            //sem_post(&cpu->interrupt_done);
            //}

            break;
        default:
            // codigo desconocido ???
            break;
        }
        // Procesar el motivo: IO, EXIT, etc. -> hacerlo con un switch
        eliminar_paquete(paquete);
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

            uint8_t id;
            recv(client_fd, &id, SIZEOF_UINT8, MSG_WAITALL); // Espera a recibir el id de la CPU
            t_CPU *cpu;
            // pthread_mutex_lock(&mutex_process_list);
            cpu = get_cpu(id);
            cpu->interrupt_fd = fd_interrupt_connection;
            // pthread_mutex_unlock(&mutex_process_list);
        }
    }

    return NULL;
}

t_CPU *get_cpu_fd(int fd)
{
    //pthread_mutex_lock(&mutex_lista_cpu);

    bool cpu_contains_fd(void *ptr)
    {
        t_CPU *aux_cpu = (t_CPU *)ptr;
        return (*(aux_cpu->dispatch_fd) == fd);
    }
    //pthread_mutex_lock(&mutex_cpu_list);
    t_CPU *aux_cpu = list_find(cpu_list, cpu_contains_fd);
    // pthread_mutex_unlock(&mutex_cpu_list);
    //pthread_mutex_unlock(&mutex_lista_cpu);

    return aux_cpu;
}

t_PCB *get_pcb_pid(int pid)
{
    bool pcb_has_pid(void *ptr)
    {
        t_PCB *pcb = (t_PCB *)ptr;
        return (pcb->PID == pid);
    }
    pthread_mutex_lock(&mutex_procesos_cargados);

    t_PCB *pcb_encontrado = list_find(procesos_cargados, pcb_has_pid);
    pthread_mutex_unlock(&mutex_procesos_cargados);

    return pcb_encontrado;
}