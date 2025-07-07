#ifndef UTILS_KERNELTASKS_H_
#define UTILS_KERNELTASKS_H_

#include "globals.h"

void *atenderKernel(void *);
void process_create(int);
void suspender_proceso(int);
void desuspender_proc(int);
void dump_memory(int socket_kernel_mem);
void liberar_pcb(t_PCB*);
/**
 * @brief Finaliza el proceso, pero le falta correcta implementación de memoria.
 * 
 */
void finalizar_proceso(int);

void loguear_metricas_proceso(t_PCB*);



#endif