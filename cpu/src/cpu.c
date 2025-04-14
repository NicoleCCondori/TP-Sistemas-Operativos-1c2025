#include <cpu.h>


int main(int argc, char* argv[]) {

    iniciar_cpu();
    //saludar("cpu");

    conectar_kernel_dispatch();
    conectar_kernel_interrupt();
    conectar_memoria();
    
    return 0;
}
