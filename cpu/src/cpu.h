#ifndef CPU_MAIN_H_
#define CPU_MAIN_H_


#include "cpu_utils.h"
#include "iniciar_cpu.h"
//#include "crear_conexiones.h"

// NOTA!!!! CADA VARIABLE QUE NECESITE DECLARAR DEBO HACERLO TAMBIEN EN
//  kernel_globals.h DECLARANDOLA PREVIAMENTE COMO extern

//VAR GLOBALES

t_dictionary *dict;

t_log* cpu_logger;
t_config* cpu_config;

int fd_cpu_dispatch;
int fd_cpu_interrupt;
int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_KERNEL_DISPATCH;
char* PUERTO_KERNEL_INTERRUPT;
int ENTRADAS_TLB;
char* REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char* REEMPLAZO_CACHE;
int RETARDO_CACHE;
char* LOG_LEVEL;

bool interrupt;


#endif