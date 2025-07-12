#include "atender_kernel.h"


void antender_kernel(){
    while(1){
        t_buffer *buffer = malloc(sizeof(t_buffer));
        buffer_recv(fd_kernel, buffer);
        
        if (buffer == NULL) {
            log_error(io_logger, "Error al recibir buffer o conexión cerrada.");
            break;
        }

        buffer->offset=0;

        /* uint32_t pid = leer_uint_32_del_buffer(buffer->stream);
        uint32_t tiempo = leer_uint_32_del_buffer(buffer->stream); */
        uint32_t pid = buffer_read_uint32(buffer);
        uint32_t tiempo = buffer_read_uint32(buffer);

        log_info(io_logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
        
        usleep(tiempo * 1000);

        uint8_t respuesta = 0;
        //enviar_int_mensaje(respuesta, fd_kernel);
        int res = send(fd_kernel, &respuesta, SIZEOF_UINT8, 0);

        if(res == -1){
            log_error(io_logger,"Error al enviar respuesta");
        }else{
            log_info(io_logger, "## PID: %d - Fin de IO", pid);

        }

        buffer_destroy(buffer); 
    }
    
    return NULL;
}
