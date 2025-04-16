#ifndef SERVIDORES_KERNEL_H_
#define SERVIDORES_KERNEL_H_

#include "kernel_utils.h"

void atender_syscall_io(char* dispositivo, int tiempo, pcb_t* proceso);
dispositivo_io_t* buscar_dispositivo_io(char* nombre_io);
void enviar_solicitud_io_al_dispositivo(dispositivo_io_t* io, int pid, int tiempo);



#endif