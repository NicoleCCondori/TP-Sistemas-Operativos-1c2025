#include "kernel_cpu.h"

bool _is_free(void *element)
{
    t_CPU *cpu = (t_CPU *)element;

    return cpu->pid_actual != -1;
}

t_CPU *get_free_cpu()
{
    list_find(cpu_list, _is_free);
}

void assign_cpu(t_PCB *pcb)
{
    // buscar CPU libre y asignarla
    t_CPU *cpu = get_free_cpu();
    pcb->exec_info.dispatch_fd = cpu->dispatch_fd;
    pcb->exec_info.interrupt_fd = cpu->interrupt_fd;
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
}