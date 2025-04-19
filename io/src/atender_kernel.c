#include "atender_kernel.h"


void antender_kernel(){
    while(1){
        t_paquete *paquete = recibir_paquete(fd_kernel);
        
        if (paquete == NULL) {
            log_error(io_logger, "Error al recibir paquete o conexión cerrada.");
            break;
        }
        
        switch (paquete->op_code) {
            case OP_PETICION_IO: {
                uint32_t pid = leer_uint_32_del_buffer(paquete->buffer);
                uint32_t tiempo = leer_uint_32_del_buffer(paquete->buffer);

                log_info(io_logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo);
                usleep(tiempo * 1000);

                t_paquete *respuesta = crear_paquete(OP_IO_COMPLETADA);
                agregar_int_a_paquete(respuesta, pid);
                enviar_paquete(respuesta, fd_kernel);
                eliminar_paquete(respuesta);
                break;
            }

            default:
                log_warning(io_logger, "Código de operación desconocido: %d", paquete->op_code);
                break;
        }

        eliminar_paquete(paquete);
    }
    
    return NULL;
}
