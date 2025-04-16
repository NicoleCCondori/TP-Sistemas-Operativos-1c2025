#ifndef CPU_UTILS_H_
#define CPU_UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <utils/hello.h>     //por makefile se buscan .h a partir de /src
#include "utils/protocolo.h"
#include "utils/server.h"

#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>





extern t_log* cpu_logger;
extern t_config* cpu_config;

extern int fd_cpu_dispatch;
extern int fd_cpu_interrupt;
extern int fd_kernel_dispatch;
extern int fd_kernel_interrupt;
extern int fd_memoria;

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_KERNEL;
extern char* PUERTO_KERNEL_DISPATCH;
extern char* PUERTO_KERNEL_INTERRUPT;
extern int ENTRADAS_TLB;
extern char* REEMPLAZO_TLB;
extern int ENTRADAS_CACHE;
extern char* REEMPLAZO_CACHE;
extern int RETARDO_CACHE;
extern char* LOG_LEVEL;

extern pthread_t hilo_kernel_dispatch;
extern pthread_t hilo_kernel_interrupt;
extern pthread_t hilo_memoria;

extern bool interrupt;

#endif