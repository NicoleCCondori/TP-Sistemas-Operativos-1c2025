#include "../include/kernel_tasks.h"

void atenderKernel(void *void_args)
{
    int socket_kernel_mem = *(int *)void_args; // Unbox the int
    free(void_args);                           // Free the allocated memory

    // Log obligatorio
    log_info(logger, "## Kernel Conectado - FD del socket: <%d>", *socket_kernel_mem);

    int cod_op;
    recv(socket_kernel_mem, &cod_op, SIZEOF_UINT8, 0);

    switch (cod_op)
    {
    case INIT_PROC:
    {

        log_info(logger, "Recibido INIT_PROC ");
        break;
    }
    case FINALIZAR_PROC:
    {
        log_info(logger, "Recibido FINALIZAR_PROC ");
        break;
    }

    case SUSPENDER_PROC:
    {
        log_info(logger, "Recibido SUSPENDER_PROC ");
        break;
    }

    case DUMP_MEMORY:
    {
        log_info(logger, "Recibido DUMP_MEMORY ");
        break;
    }

    default:
        log_warning(logger, "Código de operación desconocido: %d", cod_op);
        break;
    }

    // Se cierra la conexión con el kernel
    close(*socket_kernel_mem);
    free(socket_kernel_mem);
}