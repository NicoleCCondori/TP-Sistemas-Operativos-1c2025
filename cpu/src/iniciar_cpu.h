#ifndef INICIAR_CPU_H_
#define INICIAR_CPU_H_

#include "cpu_utils.h"

#include <cpu_escucha_k_dispatch.h>
#include <cpu_escucha_k_interrupt.h>
#include <cpu_escucha_memoria.h>

void iniciar_cpu();
void iniciar_logger();
void iniciar_configs();
void mostrar_configs();

void conectar_kernel_dispatch(int id);
void conectar_kernel_interrupt();
void conectar_memoria();

#endif