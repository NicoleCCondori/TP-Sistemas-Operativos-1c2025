

#ifndef SYSCALL_H_
#define SYSCALL_H_

#include "kernel_utils.h"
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
#include <unistd.h> // Para usar la función sleep()
#include <commons/string.h>

extern int cant_io;
extern int cant_cpu;
extern t_list *dispositivos_ios_conectados;

void *counting_blocked_time(void *args);
void syscall_io(t_PCB *pcb, char *io_name, uint32_t time);
void finalizar_proceso(t_PCB *pcb);
#endif

