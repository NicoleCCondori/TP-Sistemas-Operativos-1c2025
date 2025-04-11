#include "../include/kernel_tasks.h"

void atenderKernel(void *void_args)
{
    int fd = *(int*)void_args;  // Unbox the int
    free(void_args);            // Free the allocated memory


    log_info(logger, "Atendiendo kernel por FD: %d", fd);
}