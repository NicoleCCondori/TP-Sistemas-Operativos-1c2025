#ifndef KERNEL_CPU_H_
#define KERNEL_CPU_H_

#include "kernel_utils.h"

void exec(t_PCB *pcb);
void *atender_cpu(void *arg);
void *recibir_conexiones_cpu_interrupt();
void assign_cpu(t_PCB *pcb);
void interrupt_process(t_PCB *pcb);

#endif