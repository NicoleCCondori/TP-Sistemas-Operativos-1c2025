#ifndef INICIAR_CPU_H_
#define INICIAR_CPU_H_

#include "cpu_utils.h"

#include <cpu_escucha_k_dispatch.h>
#include <cpu_escucha_k_interrupt.h>
#include "operaciones_kernel.h"
#include "operaciones_memoria.h"

extern t_log *cpu_logger;
extern t_config *cpu_config;
extern t_dictionary *dict;

extern int fd_cpu_dispatch;
extern int fd_cpu_interrupt;
extern int fd_kernel_dispatch;
extern int fd_kernel_interrupt;
extern int fd_memoria;

extern char *IP_MEMORIA;
extern char *PUERTO_MEMORIA;
extern char *IP_KERNEL;
extern char *PUERTO_KERNEL_DISPATCH;
extern char *PUERTO_KERNEL_INTERRUPT;
extern int ENTRADAS_TLB;
extern char *REEMPLAZO_TLB;
extern int ENTRADAS_CACHE;
extern char *REEMPLAZO_CACHE;
extern int RETARDO_CACHE;
extern char *LOG_LEVEL;

extern pthread_t hilo_kernel_dispatch;
extern pthread_t hilo_kernel_interrupt;
extern pthread_t hilo_memoria;

extern uint32_t tamanio_pagina;
extern uint32_t cant_entradas_tabla;
extern uint32_t cant_niveles;

extern bool interrupt;
extern bool interrupt_signal;
extern bool contexto_enviado;

extern t_list *tlb_list;
extern op_algorythm algoritmo_sustitucion;
extern t_dictionary *alg_sustitucion_term;
extern uint32_t LRU_counter;

extern t_list *cache_list;
extern op_algorythm algoritmo_cache;
extern t_dictionary *alg_cache_term;
extern uint32_t clock_puntero;

extern pthread_mutex_t mutex_cpu;

void iniciar_cpu(uint32_t ,char*, char*);
void iniciar_logger();
void iniciar_configs(char*);
void mostrar_configs();
void iniciar_configs_memoria(char*);
void dict_memory_inst();
void iniciar_lists();

void conectar_kernel_dispatch(uint8_t id);
void conectar_kernel_interrupt(uint8_t id);

void retardo_cache();

void liberar_cpu();

#endif