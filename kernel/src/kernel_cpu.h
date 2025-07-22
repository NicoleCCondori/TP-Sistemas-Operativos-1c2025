#ifndef KERNEL_CPU_H_
#define KERNEL_CPU_H_

#include "kernel_utils.h"

void exec(t_PCB *pcb);
void *atender_cpu(void *arg);
void *recibir_conexiones_cpu_interrupt();
void assign_free_cpu(t_PCB *pcb);
void interrupt_process(t_PCB *pcb, t_PCB *pcb_max_time);
t_CPU *get_free_cpu();

t_CPU *get_cpu_fd(int fd);
t_PCB *get_pcb_pid(int pid);
t_CPU *get_free_cpu();

extern t_PCB* pcb_objetivo;


#endif