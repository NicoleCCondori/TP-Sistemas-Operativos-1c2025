#include <cpu.h>

int main(int argc, char *argv[])
{
    // descomentar para entrega

    // if (argc!=1){
    //     fprintf(stderr, "Error: faltan argumentos.");
    //     return EXIT_FAILURE;
    // }
    // IDENTIFICADOR HARDCOADEADO::::
    int id = 5;
    iniciar_cpu();
    // saludar("cpu");

    conectar_kernel_dispatch(id);
    conectar_kernel_interrupt();
    conectar_memoria();

    return 0;
}
