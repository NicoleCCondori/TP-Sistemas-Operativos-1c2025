#include "crear_conexion.h"

void conexion_io_kernel()
{
    log_info(io_logger, "Creando conexion con Kernel...");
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
    t_paquete *paquete = crear_paquete(HANDSHAKE);
    agregar_string_a_paquete(paquete, nombre_io);
    agregar_int_a_paquete(paquete, IO_MODULO); // SERIA MEJOR AGREGAR UINT8_T?? --> en protocolo.h  typedef enum : uint8_t { ... } op_module;
    enviar_paquete(paquete, fd_kernel);
    eliminar_paquete(paquete);

    log_info(io_logger, "Se envio HANDSHAKE con nombre: %s", nombre_io);

    int respuesta;
    if (recv(fd_kernel, &respuesta, sizeof(int), MSG_WAITALL) <= 0)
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
