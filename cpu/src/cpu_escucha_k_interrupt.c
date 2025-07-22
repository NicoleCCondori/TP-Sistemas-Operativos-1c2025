#include <cpu_escucha_k_interrupt.h>

void cpu_escucha_kernel_interrupt(void *args)
{
    // log_info(cpu_logger, "Ingresamos a cpu escucha kernel interrupt");
    // log_trace(cpu_logger, "## Llega interrupción al puerto Interrupt");
    int *fd_ = (int *)args;
    // free(args);

    while (1)
    {
        uint8_t val = 10; // para recebir cualquier cosa
        // recv(*fd_, &val, sizeof(uint8_t), 0); // se queda esperando recebiendo mensajer por el puerto de interrupt
        ssize_t bytes_recibidos = recv(*fd_, &val, SIZEOF_UINT8, MSG_WAITALL);
        //log_info(cpu_logger,"recibido interrupt: %d", val);
        if (bytes_recibidos <= 0)
        {
            log_error(cpu_logger, "Se cerró el socket de interrupciones o hubo un error");
            break; // o exit o cerrar recursos
        }

        log_info(cpu_logger, "## Llega interrupción al puerto Interrupt");

        pthread_mutex_lock(&mutex_cpu);
        interrupt = true;
        //interrupt_signal = true;
        pthread_mutex_unlock(&mutex_cpu);
    }
    // al salir deberia cerrar la conexion de dispatch???
}