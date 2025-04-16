#include <cpu_escucha_k_interrupt.h>

void *cpu_escucha_kernel_interrupt(void* args){ //consultar estructura a utilizar
    int *fd_ = (void *)args;
    free(args);
    
    uint8_t val = 0;
    recv(*fd_, &val, sizeof(uint8_t), 0);
    // FALTA MUTEX
    interrupt = true;
}