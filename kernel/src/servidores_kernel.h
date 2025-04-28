#ifndef SERVIDORES_KERNEL_H_
#define SERVIDORES_KERNEL_H_

#include "kernel_utils.h"

void *conexiones_io();
void iniciar_servidores_kernel();
int connect_to_memory();
void *atender_io(void *arg);


#endif