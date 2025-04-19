#ifndef OPERACIONES_KERNEL_H_
#define OPERACIONES_KERNEL_H_

#include<pthread.h>
#include"cpu.h"

/* void *atenter_dispatch(void);
void dispatch(int client_dispatch_fd);
void *atender_interrupt(void); */
bool check_interrupt();

#endif