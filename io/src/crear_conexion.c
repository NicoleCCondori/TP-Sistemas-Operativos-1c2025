#include "crear_conexion.h"

void conexion_io_kernel(){
    log_info(io_logger, "Creando conexion con Kernel...");
    fd_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);

    if (fd_kernel == -1) {
        log_error(io_logger, "No se pudo conectar con Kernel, reintentar");
        return;
    }
    
    gestionar_handshake_io();

}




void gestionar_handshake_io(){
    enviar_mensaje_string(nombre_io, fd_kernel);
    log_info(io_logger, "Mensaje enviado: %s", nombre_io);

    int respuesta;
    recv(fd_kernel, &respuesta, sizeof(int), MSG_WAITALL);

    if (respuesta == 0) {
        log_info(io_logger, "Handshake con Kernel exitoso.");
    } else {
        log_error(io_logger, "Handshake con Kernel falló.");
        close(fd_kernel);
        exit(EXIT_FAILURE);
    }
    
}





