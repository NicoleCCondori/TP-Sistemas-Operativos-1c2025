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
            // atender_cliente(log, client_connection, atenderKernel);
            atender_cliente(client_connection, atenderKernel);
            break;
        case CPU_DISPATCH:
            // atender_cliente(log, client_connection, atenderCpu);
            log_info(logger, "Se conectó CPU");
            atender_cliente(client_connection, (void *)atenderCpu);
            break;
        case -1:
            log_info(logger, "Alguien no deseado quizo entrar");
            free(client_connection);
            close(client_fd);
            break;
        default:
            break;
        }
    }
}
