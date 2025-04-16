#include "crear_conexion.h"

void conexion_io_kernel(){
    log_info(io_logger, "Creando conexion con Kernel...");
    fd_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);

    if (fd_kernel == -1) {
        log_error(io_logger, "No se pudo conectar con Kernel, reintentar");
        return;
    }

    enviar_mensaje_string(nombre_io, fd_kernel);
    log_info(io_logger, "Mensaje enviado: %s", nombre_io);

}





