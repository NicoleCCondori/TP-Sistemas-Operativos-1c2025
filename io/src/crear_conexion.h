#ifndef CREAR_CONEXION_H_
#define CREAR_CONEXION_H_

#include "io_utils.h"


void conexion_io_kernel();
void gestionar_handshake_como_cliente(int fd_conexion, const char* modulo_destino, t_log* logger);
void enviar_handshake(int fd_conexion);
 

#endif 