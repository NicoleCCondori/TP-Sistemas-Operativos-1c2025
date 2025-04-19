#include <cpu.h>

int main(int argc, char *argv[])
{
    // descomentar para entrega

    // if (argc!=1){
    //     fprintf(stderr, "Error: faltan argumentos.");
    //     return EXIT_FAILURE;
    // }
    // IDENTIFICADOR HARDCOADEADO::::
    
    /*if (argc != 2) {
        fprintf(stderr, "Uso correcto: %s <ID_CPU>\n", argv[0]);
        return EXIT_FAILURE;
    }*/

    //uint32_t id = atoi(argv[1]);
    uint32_t id = 5;
  
    iniciar_cpu(id);

    log_info(cpu_logger, "Es la CPU con id: %d", id);

    conectar_kernel_dispatch(id);
    conectar_kernel_interrupt(id);
    conectar_memoria();

    return 0;
}
