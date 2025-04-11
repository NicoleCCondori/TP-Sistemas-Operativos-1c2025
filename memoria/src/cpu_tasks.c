#include"../include/cpu_tasks.h"

void atenderCpu(void *void_args)
{
    int socket_cpu_mem = *(int *)void_args; // Unbox the int
    free(void_args);            // Free the allocated memory

    log_info(logger, "## CPU Conectado - FD del socket: <%d>", *socket_cpu_mem);

    // Se cierra la conexión con el cpu
    close(*socket_cpu_mem);
    free(socket_cpu_mem);
}