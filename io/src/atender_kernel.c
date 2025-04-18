#include "atender_kernel.h"


void antender_kernel(){
    while(1){
        uint32_t pid;
        uint32_t tiempo;

        t_buffer* buffer = recibir_buffer(fd_kernel);
        if (!buffer){
            log_error (io_logger, "Fallo al recibir el buffer");
            return;
        }

        pid = buffer_read_uint32(buffer);
        tiempo = buffer_read_uint32(buffer);
        log_info(io_logger, "## PID: <PID> - Inicio de IO - Tiempo: <TIEMPO_IO>", pid, tiempo);
        usleep(tiempo *1000);
        log_info(io_logger, ## PID: <PID> - Fin de IO,pid);

        uint32_t confirmacion = 0;
        send(fd_kernel, &confirmacion, sizeof(uint32_t),0);
        free(buffer->stream);
        free(buffer);
    }
}
