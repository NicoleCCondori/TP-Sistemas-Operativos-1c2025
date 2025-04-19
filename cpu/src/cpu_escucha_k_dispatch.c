#include <cpu_escucha_k_dispatch.h>

void *cpu_escucha_kernel_dispatch(void *args){ 
    log_info(cpu_logger, "Ingresamos a cpu escucha kernel dispatch");
    //int *fd_ = (int *)args;
    //free(args);
    while (1)
    {
        // Recibir el paquete( PID / PC) de kernel
        /*t_paquete *paquete_recv = malloc(sizeof(t_paquete));
        crear_buffer(paquete_recv);
        recv(*fd_, &paquete_recv->buffer->size, SIZEOF_UINT32, 0);

        paquete_recv->buffer->stream = malloc(paquete_recv->buffer->size);
        recv(*fd_, paquete_recv->buffer->stream, paquete_recv->buffer->size, 0);
        // PID - TID - REGISTROS
        uint32_t PID = buffer_read_uint32(paquete_recv->buffer);
        uint32_t PC = buffer_read_uint32(paquete_recv->buffer);
        eliminar_paquete(paquete_recv);*/

        // Conectarse a memoria
        /*
        int memoria_fd = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        send_handshake(cpu_logger, memoria_fd, "CPU/MEMORIA", CPU);
        char *instruccion;
        // QUEDA PENDIENTE LA MMU
        // while (check_interrupt())
        while (!interrupt)
        {
            instruccion = fetch(memoria_fd, PID, PC);
            decode_execute(instruccion, &registro, pid, PC, client_dispatch_fd);
            update_context(memoria_fd, registro, pid, PC);
        }*/
    }
    return NULL;
}
