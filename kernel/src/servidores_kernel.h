#ifndef SERVIDORES_KERNEL_H_
#define SERVIDORES_KERNEL_H_

#include "kernel_utils.h"

void conexiones_io();
void* atender_io(void* atender);
//void conexiones_cpu_dispatch();
//void conexiones_cpu_interrupt();



#endif