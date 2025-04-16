#ifndef KERNEL_GLOBALS_H_
#define KERNEL_GLOBALS_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <time.h>
#include <pthread.h>
#include <utils/server.h>
#include <utils/protocolo.h>
#include <unistd.h>  // Para usar la función sleep()



typedef struct
{
    char* nombre;
    int socket_fd;
    t_queue* cola_bloqueados;  // procesos bloqueados esperando esta IO
    bool esta_libre;  //tambien se podria verificar si la cola esta vacia????
}dispositivo_io_t;

typedef struct {
    int pid;
    int tiempo_bloqueo;
    //pcb_t* pcb;       //solo dice que se manda el pid y el tiempo(no lo veo necesario)
} proceso_io_t;

typedef struct{
    int pid;
    int pc; // Program Counter
    t_dictionary* metricas_estado;       // ej: {"READY": 3, "EXEC": 2}
    t_dictionary* metricas_tiempo;       // ej: {"READY": 1500ms, "EXEC": 4200ms}
    struct timespec tiempo_inicio_estado; // marca el momento de entrada al estado actual
    char* estado_actual;
}pcb_t;

extern int cant_io;
extern int cant_cpu;
extern t_list* dispositivos_ios_conectados;


extern int cant_io;
extern int cant_cpu;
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