#include "crear_conexion.h"

void conexion_io_kernel(){
    log_info(io_logger, "Creando conexion con Kernel...");
    fd_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);

    gestionar_handshake_como_cliente(fd_kernel, "KERNEL", io_logger);
}

void gestionar_handshake_como_cliente(int fd_conexion, const char* modulo_destino, t_log* logger){ 
	enviar_handshake(fd_conexion);

	int respuesta_handshake = recibir_operacion(fd_conexion);
	if(respuesta_handshake == 0){
		log_warning(logger, "HANDSHAKE CON %s [EXITOSO]", modulo_destino);
	} else {
		log_error(logger, "Error en handshake con %s", modulo_destino);
		exit(EXIT_FAILURE);
	}	
}


void enviar_handshake(int fd_conexion) {
	int tamanio = strlen(nombre_io) + 1; // incluye \0
	void* a_enviar = malloc(tamanio + sizeof(int));
	memcpy(a_enviar, &tamanio, sizeof(int));
	memcpy(a_enviar + sizeof(int), nombre_io, tamanio);
	send(fd_conexion, a_enviar, tamanio + sizeof(int), 0);
	free(a_enviar);
}

