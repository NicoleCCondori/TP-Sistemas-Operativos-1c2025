#include "syscall.h"


//////////////////////////////////////IO///////////////////////////////////////////////////////////

//nota: definir estructura pcb(minimo debe tener pid, pc, me, mt)

void atender_syscall_io(char* nombre_io, int tiempo_bloqueo, pcb_t* proceso){
    dispositivo_io_t* io = buscar_dispositivo_io(nombre_io);

    if(io ==NULL){
        log_error(kernel_logger, "Dispositivo IO '%s' no se encuentra conectado. Finalizando proceso %d", nombre_io, proceso->pid);
        mover_proceso_a_exit(proceso);      //desarrollar
        return;
    }

    log_info(kernel_logger, "Proceso %d solicita IO '%s' por %d ms.", proceso->pid, nombre_io, tiempo_bloqueo);

    queue_push(io->cola_bloqueados, proceso);
    cambiar_estado_proceso(proceso, BLOCKED);       //desarrollar

    if(io->esta_libre){
        proceso_io_t* siguiente = queue_pop(io->cola_bloqueados);
        if (siguiente != NULL) {
            enviar_solicitud_io_al_dispositivo(io, siguiente->pid, tiempo_bloqueo);
            io->esta_libre = false;
    }
}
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



dispositivo_io_t* buscar_dispositivo_io(char* nombre_io){
    for(int i = 0; i < list_size(dispositivos_ios_conectados); i++){
        dispositivo_io_t* disp_io = list_get(dispositivos_ios_conectados, i);
        if(strcmp(disp_io->nombre, nombre_io)==0){
            return disp_io;
        }
        
    }
    return NULL;
}

void enviar_solicitud_io_al_dispositivo(dispositivo_io_t* io, int pid, int tiempo){
    //desarrollar con envio de paquete(cuando lo envia deberia usar el esperar_cliente para escuchar la respuesta)
    return;
}