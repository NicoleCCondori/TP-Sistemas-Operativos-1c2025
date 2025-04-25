#ifndef INICIAR_KERNEL_H_
#define INICIAR_KERNEL_H_

#include "kernel_utils.h"

void iniciar_kernel();
void iniciar_logger();
void iniciar_configs();
void mostrar_configs();
void iniciar_semaforos();
void iniciar_lists();
void iniciar_dicts();

void planificar();
void planificar_largo_plazo();
void planificar_corto_plazo();
void to_ready(void);

int estimate(t_PCB *pcb);
bool _lesser_size(void *a, void *b);
bool _shortest_job(void *a, void *b);
t_PCB *elegir_new_pcb_segun_algoritmo();
t_PCB *elegir_ready_pcb_segun_algoritmo_sin_desalojo();

void exec_pcb();

#endif