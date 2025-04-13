#ifndef KERNEL_GLOBALS_H_
#define KERNEL_GLOBALS_H_

#include <stdlib.h>
#include <stdio.h>
#include <utils/shared.h>     //por makefile se buscan .h a partir de /src
#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>

extern t_log* kernel_logger;
extern t_config* kernel_config;

extern int fd_kernel_io;
extern int fd_kernel_dispatch;
extern int fd_kernel_interrupt;

extern int fd_memoria;
extern int fd_cpu_dispatch;
extern int fd_cpu_interrupt;
extern int fd_io;

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;
extern char* ALGORITMO_PLANIFICACION;
extern char* ALGORITMO_COLA_NEW;
extern double ALFA;
extern int TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;


#endif