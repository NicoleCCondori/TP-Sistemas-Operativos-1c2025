#include "atender_kernel.h"


void antender_kernel(){
    while(1){
        t_buffer *buffer = recibir_buffer(fd_kernel);
        
        if (buffer == NULL) {
            log_error(io_logger, "Error al recibir buffer o conexión cerrada.");
            break;
        }
        
        uint32_t pid = leer_uint_32_del_buffer(buffer->stream);
        uint32_t tiempo = leer_uint_32_del_buffer(buffer->stream);
        log_info(io_logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
        usleep(tiempo * 1000);
    // enviar uint32_t respuesta = 0
        t_buffer *buffer_respuesta = buffer_create(sizeof(uint32_t));
        uint32_t respuesta = (uint32_t) OP_IO_COMPLETADA;
        buffer_add_uint32(buffer_respuesta ,respuesta);
        buffer->offset= 0;
        enviar_buffer(buffer_respuesta, fd_kernel);

        buffer_destroy(buffer);
        buffer_destroy(buffer_respuesta);  
        
    }
    
    return NULL;
}
