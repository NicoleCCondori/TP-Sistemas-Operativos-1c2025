#include <../include/globals.h>

int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s [nombre_config_memoria]\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *nombre_config = argv[1];

    init_globals(nombre_config);
    int server_fd = 0;
    int client_fd = 0;

    // Memoria como sv
    server_fd = iniciar_servidor(logger, config_get_string_value(config, "PUERTO_ESCUCHA"));

    while ((client_fd = esperar_cliente(logger, server_fd)) != -1)
    {
        // Nuevo socket de conexión para cada nuevo cliente
        int *client_connection = malloc(sizeof(client_fd));
        *client_connection = client_fd;
        switch (recv_handshake(logger, *client_connection))
        {
        case KERNEL:
            pthread_t kernel_thread;
            pthread_create(&kernel_thread, NULL, atenderKernel, client_connection);
            pthread_detach(kernel_thread);
            break;
        case CPU_DISPATCH:
            pthread_t cpu_thread;
            pthread_create(&cpu_thread, NULL, (void*)atenderCpu, client_connection);
            pthread_detach(cpu_thread);
            break;
        case -1:
            log_debug(logger, "Alguien no deseado quizo entrar");
            free(client_connection);
            close(client_fd);
            break;
        default:
            break;
        }
    }
}
