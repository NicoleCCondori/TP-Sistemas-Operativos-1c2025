#ifndef INICIAR_KERNEL_H_
#define INICIAR_KERNEL_H_

#include "kernel_utils.h"

void iniciar_kernel();
void iniciar_logger();
void iniciar_configs();
void mostrar_configs();
void iniciar_semaforos();
void iniciar_lists();

void planificar();
void planificar_largo_plazo();
void planificar_corto_plazo();
void to_ready(void);

void exec_pcb();

#endif