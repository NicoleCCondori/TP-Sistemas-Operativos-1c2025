#include <cpu_escucha_k_interrupt.h>

void *cpu_escucha_kernel_interrupt(void*){ //consultar estructura a utilizar
    while(1){
        log_info(cpu_logger, "Cpu escucha a kernel interrupt!!");
    }
}