#include "kernel_utils.h"

void* recibir_conexiones_cpu(){
    int server_fd = 0;
    int client_fd = 0;

    // Memoria como sv
    server_fd = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_DISPATCH);
    while ((client_fd = esperar_cliente(kernel_logger, server_fd)) != -1){
        // Recibir identificador de CPU
        uint8_t id;
        int *client_connection = malloc(sizeof(client_fd));
        *client_connection = client_fd;
        recv(client_fd, &id,SIZEOF_UINT8, MSG_WAITALL);
        t_CPU *new_cpu = malloc(sizeof(t_CPU));
        new_cpu->ID = id;
        new_cpu->fd_connection = client_connection;
        new_cpu->pid_actual = -1; // La CPU se marca como disponible.
        // agregar cpu a la lista de cpus disponibles
        list_add(cpu_list, new_cpu);
        
        atender_cpu(client_connection);
    }
}

void *atender_cpu(void *arg)
{
    int *socket_connection = (int *)arg;
    free(arg);
    uint8_t op_code;
    while (1)
    {
        recv(*socket_connection, &(op_code), SIZEOF_UINT8, MSG_WAITALL); // Esperamos
                                                                         // Lo que la CPU devuelva
        // Procesar el motivo: IO, EXIT, etc. -> hacerlo con un switch
    }

    return NULL;
}