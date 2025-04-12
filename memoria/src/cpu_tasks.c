#include "../include/cpu_tasks.h"

void atenderCpu(void *void_args)
{
    int *socket_cpu_mem = (int *)void_args; // Unbox the int
    free(void_args);                        // Free the allocated memory

    log_info(logger, "## CPU Conectado - FD del socket: <%d>", *socket_cpu_mem);

    int cod_op;
    recv(*socket_cpu_mem, &cod_op, SIZEOF_UINT8, 0);

    switch (cod_op)
    {
    case OP_GET_INSTRUCTION:
        log_info(logger, "Recibido GET_INSTRUCTION desde CPU");
        // recibir PID + PC, buscar pseudocódigo y responder
        break;

    case OP_READ_MEM:
        log_info(logger, "Recibido READ_MEM desde CPU");
        // recibir dirección + tamaño, devolver contenido
        break;

    case OP_WRITE_MEM:
        log_info(logger, "Recibido WRITE_MEM desde CPU");
        // recibir dirección + tamaño + buffer, escribir y responder OK
        break;

    default:
        log_warning(logger, "Código de operación desconocido desde CPU: %d", cod_op);
        break;
    }

    // Se cierra la conexión con el cpu
    close(*socket_cpu_mem);
    free(socket_cpu_mem);
}