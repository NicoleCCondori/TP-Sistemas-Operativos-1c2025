#ifndef KERNEL_MAIN_H_
#define KERNEL_MAIN_H_

#include "kernel_utils.h"
#include "iniciar_kernel.h"
#include "servidores_kernel.h"
#include <readline/readline.h>

// NOTA!!!! CADA VARIABLE QUE NECESITE DECLARAR DEBO HACERLO TAMBIEN EN
//  kernel_globals.h DECLARANDOLA PREVIAMENTE COMO extern

// VAR GLOBALES
int cant_io;
int cant_proc;
int cant_cpu;
t_list *dispositivos_ios_conectados = NULL;
t_list *cpu_libres;
t_list *procesos_cargados;
// Listas de estados
t_list *new_list;
t_list *ready_list;
t_list *exec_list;
t_list *suspended_list;

t_log *kernel_logger;
t_config *kernel_config;

int fd_kernel_io;
int fd_kernel_dispatch;
int fd_kernel_interrupt;

int fd_memoria;
int fd_cpu_dispatch;
int fd_cpu_interrupt;
int fd_io;

char *IP_MEMORIA;
char *PUERTO_MEMORIA;
char *PUERTO_ESCUCHA_DISPATCH;
char *PUERTO_ESCUCHA_INTERRUPT;
char *PUERTO_ESCUCHA_IO;
char *ALGORITMO_CORTO_PLAZO;
char *ALGORITMO_LARGO_PLAZO;
double ALFA;
int ESTIMACION_INICIAL;
int TIEMPO_SUSPENSION;
char *LOG_LEVEL;

op_algorythm long_algorythm;
op_algorythm short_algorythm;

//MUTEX
pthread_mutex_t mutex_lista_cpu;
pthread_mutex_t mutex_lista_ios;
pthread_mutex_t mutex_new_list;
pthread_mutex_t mutex_ready_list;
pthread_mutex_t mutex_suspended_list;
pthread_mutex_t mutex_exec_list;
pthread_mutex_t mutex_planificador;
pthread_mutex_t mutex_procesos_cargados;
pthread_cond_t comenzar_planificador;


sem_t signal_ready;
sem_t signal_new;
sem_t signal_cpu_available;
sem_t signal_ready_suspend;

// dicts
t_dictionary *status_dict;
t_dictionary *long_term_algorythm;
t_dictionary *short_term_algorythm;
t_dictionary *io_dict;
#endif