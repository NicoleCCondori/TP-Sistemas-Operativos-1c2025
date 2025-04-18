#ifndef INICIAR_CPU_H_
#define INICIAR_CPU_H_

#include "cpu_utils.h"

#include <cpu_escucha_k_dispatch.h>
#include <cpu_escucha_k_interrupt.h>
#include <cpu_escucha_memoria.h>

void iniciar_cpu(uint32_t id);
void iniciar_logger();
void iniciar_configs();
void mostrar_configs();

void conectar_kernel_dispatch(uint32_t id);
void conectar_kernel_interrupt(uint32_t id);
void conectar_memoria();

#endif