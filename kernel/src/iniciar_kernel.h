#ifndef INICIAR_KERNEL_H_
#define INICIAR_KERNEL_H_

#include "kernel_utils.h"

void iniciar_kernel(char*);
void iniciar_logger();
void iniciar_configs(char*);
void mostrar_configs();
void iniciar_semaforos();
void iniciar_lists();
void iniciar_dicts();

void planificar();
void planificar_largo_plazo();
void planificar_corto_plazo();
void planificar_mediano_plazo();
void exec_pcb(void);
void to_ready(void);
void susp_ready(void);

int estimate(t_PCB *pcb);
bool _lesser_size(void *a, void *b);
bool _shortest_job(void *a, void *b);
t_PCB *elegir_new_pcb_segun_algoritmo(t_list **state_list);
t_PCB *elegir_ready_pcb_segun_algoritmo_sin_desalojo();
bool _shortest_job(void *a, void *b);
void *_min_job(void *a, void *b);
t_list *exec_list_sin_interrupcion();


#endif