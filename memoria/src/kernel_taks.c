#include "../include/kernel_tasks.h"

void atenderKernel(void *void_args)
{
    int socket_kernel_mem = *(int *)void_args; // Unbox the int
    free(void_args);                           // Free the allocated memory

    // Log obligatorio
    log_info(logger, "## Kernel Conectado - FD del socket: <%d>", *socket_kernel_mem);

    // Se cierra la conexión con el kernel
    close(*socket_kernel_mem);
    free(socket_kernel_mem);
}