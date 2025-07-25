#include "crear_conexion.h"

void conexion_io_kernel()
{
    log_debug(io_logger, "Creando conexion con Kernel...");
    fd_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);

    if (fd_kernel == -1)
    {
        log_error(io_logger, "No se pudo conectar con Kernel, reintentar");
        return;
    }

    bool conectado = gestionar_handshake_io();

    if (!conectado)
    {
        close(fd_kernel);
        return;
    }
}

bool gestionar_handshake_io()
{
    enviar_int_mensaje(IO_MODULO, fd_kernel);

    log_debug(io_logger, "Se envio HANDSHAKE");

    enviar_mensaje_string(nombre_io, fd_kernel);
    log_debug(io_logger, "Se envio HANDSHAKE con nombre: %s", nombre_io);

    uint8_t respuesta;
    if (recv(fd_kernel, &respuesta, sizeof(uint8_t), MSG_WAITALL) <= 0)
    {
        log_error(io_logger, "Fallo al recibir respuesta de HANDSHAKE");
        return false;
    }

    if (respuesta != 0)
    {
        log_error(io_logger, "Handshake rechazado por Kernel.");
        return false;
    }

    log_info(io_logger, "Handshake con Kernel exitoso.");
    return true;
}
