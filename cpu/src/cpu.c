#include <cpu.h>

int main(int argc, char *argv[])
{
    // descomentar para entrega

    if (argc < 4) {
        fprintf(stderr, "Uso: %s [identificador] [nombre_config_cpu] [nombre_config_memo]\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Obtener identificador (int)
    uint32_t identificador = atoi(argv[1]);

    // Obtener archivo de config
    char* nombre_config_cpu = argv[2];
    char* nombre_config_memo = argv[3];

    //uint32_t id = 5;
  
    iniciar_cpu(identificador, nombre_config_cpu, nombre_config_memo);
    
    log_debug(cpu_logger, "Es la CPU con id: %d", identificador);

    conectar_kernel_dispatch(identificador);
    conectar_kernel_interrupt(identificador);

    readline("> ");
    liberar_cpu();
    return 0;
}
