#include <cpu_escucha_k_dispatch.h>

void cpu_escucha_kernel_dispatch(void *args)
{
    log_info(cpu_logger, "Ingresamos a cpu escucha kernel dispatch");
    int *fd_ = (int *)args;
    while (1)
    {
        log_trace(cpu_logger, "CPU ESPERA EL PID Y EL PC");
        // Recibir el buffer( PID / PC) de kernel
        t_buffer *buffer_received;
        buffer_received = malloc(sizeof(t_buffer));
        buffer_recv(fd_, buffer_received);

        // PID - TID - REGISTROS
        uint32_t PID = buffer_read_uint32(buffer_received);
        uint32_t PC = buffer_read_uint32(buffer_received);
        buffer_destroy(buffer_received);

        // Conectarse a memoria
        int memoria_fd = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        send_handshake(cpu_logger, memoria_fd, "CPU/MEMORIA", CPU);

        char *instruccion;
        pthread_mutex_lock(&mutex_cpu);
        interrupt = false;
        pthread_mutex_unlock(&mutex_cpu);
        // QUEDA PENDIENTE LA MMU
        while (!check_interrupt())
        {
            instruccion = fetch(memoria_fd, PID, PC);
            // decode_execute(instruccion, &registro, pid, PC, client_dispatch_fd);
            // update_context(memoria_fd, registro, pid, PC);
            log_info(cpu_logger, "Llegó la instrucción <%s>", instruccion);
            readline("> PARO EL PROGRAMA ");
        }
        close(memoria_fd);
    }
    close(*fd_);
    free(args);
    return NULL;
}
