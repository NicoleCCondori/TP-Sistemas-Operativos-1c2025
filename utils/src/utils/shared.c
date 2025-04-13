#include <utils/shared.h>

//void saludar(char* quien) {
//    printf("Hola desde %s!!\n", quien);
//


bool validar_parametros_incorrectos_main(int argc, int parametros_esperados, char** argv){
	if (argc < parametros_esperados) {
	    fprintf(stderr, "Uso: %s <ruta_archivo_configuracion>\n", argv[0]);
	    return true;
	}else{
		return false;
	}
}

//CLIENTE

int crear_conexion(char *ip, char* puerto, t_log* logger)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	//lo que sigue es por si es necesario que puerto sea int
	//char puerto_char[8];
	//sprintf(puerto_char, "%d", puerto);
	//const char* puerto_const_char= puerto_char;	a getaddrinfo en lugar de puerto iria puerto_const_char
	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	//int socket_cliente = 0;
	int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a conectarlo

	connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);
	if(socket_cliente == -1){
		log_error(logger, "No se pudo realizar la conexion correctamente.");
		exit(EXIT_FAILURE);
	}

	freeaddrinfo(server_info);

	return socket_cliente;
}


//SERVIDOR

//Modifico la siguiente funcion ya que los valores van a depender 
//de cada modulo al iniciar las configs.
//De igual manera ocurre con msj; para memoria dira memoria inicializada,
//para cpu cpu inicializada, etc

int iniciar_servidor(char* puerto, t_log* logger, char* mensaje_serv)       //obtener previamente el puerto para cada modulo y el logger, y su msj correspondiente
{
	// Quitar esta línea cuando hayamos terminado de implementar la funcion
	//assert(!"no implementado!");

	int socket_servidor;

	struct addrinfo hints, *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	//char puerto_char[8];			idem anterior
	//sprintf(puerto_char, "%d", puerto);
	//const char* puerto_const_char= puerto_char;

	getaddrinfo(NULL, puerto, &hints, &server_info);

	// Creamos el socket de escucha del servidor
	socket_servidor = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);

	// Asociamos el socket a un puerto

	bind(socket_servidor, server_info->ai_addr, server_info->ai_addrlen);

	// Escuchamos las conexiones entrantes

	listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(server_info);
	log_info(logger, "SERVER: %s", mensaje_serv);

	return socket_servidor;
}


//Nuevamente el logger dependera de cada conexion
int esperar_cliente(int socket_servidor, t_log* logger, char* mensaje)      //seria bueno agregar mensaje, OPCIONAL SI QUIEREN LO SACAMOS
{
	// Quitar esta línea cuando hayamos terminado de implementar la funcion
	//assert(!"no implementado!");

	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente %s", mensaje);

	return socket_cliente;
}


// int recibir_operacion(int socket_cliente)
// {
// 	int cod_op;
// 	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
// 		return cod_op;
// 	else
// 	{
// 		close(socket_cliente);
// 		return -1;
// 	}
// }







//HANDSHAKE


void gestionar_handshake_como_cliente(int fd_conexion, const char* modulo_destino, t_log* logger){ 
	enviar_handshake(fd_conexion);
	int respuesta_handshake = recibir_operacion(fd_conexion);
	if(respuesta_handshake == HANDSHAKE){
		log_warning(logger, "HANDSHAKE CON %s [EXITOSO]", modulo_destino);
		enviar_handshake(fd_conexion);
		
	}else{
		log_error(logger, "Error en handshake con %s", modulo_destino);
		exit(EXIT_FAILURE);
		}	
}

void enviar_handshake(int conexion){
	void* coso_a_enviar = malloc(sizeof(int));
	int saludar = HANDSHAKE;
	memcpy(coso_a_enviar, &saludar, sizeof(int));
	send(conexion, coso_a_enviar, sizeof(int), 0);
	free(coso_a_enviar);
}

op_code recibir_operacion(int socket_cliente) 
{
	op_code cod_op;
	int bytesRecibidos = recv(socket_cliente, &cod_op, sizeof(op_code), MSG_WAITALL);
	if(bytesRecibidos > 0) {
	    if(bytesRecibidos != sizeof(int)) {
	        printf("Recibidos %d bytes, esperaba %zu bytes\n", bytesRecibidos, sizeof(int));
	    }
	    return cod_op;
	} else if (bytesRecibidos == 0) {
		printf("El cliente cerró la conexión.\n");
		close(socket_cliente);
		return -1;
	} else {
		printf("Error al recibir el codigo de operacion\n");
		close(socket_cliente);
		return -2;
	}
}


void gestionar_handshake_como_server(int conexion, t_log* logger, const char* modulo_destino){
	int code_op = recibir_operacion(conexion);
	switch (code_op) {
		case HANDSHAKE:
			enviar_handshake(conexion);
			int respuesta_handshake = recibir_operacion(conexion);
			if(respuesta_handshake == HANDSHAKE){
				log_warning(logger, "HANDSHAKE CON %s [EXITOSO]", modulo_destino);
			}else{
				log_error(logger, "Error en handshake con %s", modulo_destino);
				}
			break;
		case -1:
			log_error(logger, "Desconexion en HANDSHAKE\n");
			exit(EXIT_FAILURE);
			break;
		default:
			log_error(logger, "ERROR EN HANDSHAKE: Operacion desconocida\n");
			exit(EXIT_FAILURE);
			break;
	}
}



void enviar_mensaje_string(char* mensaje, int socket_cliente){
	int tamanio = strlen(mensaje)+1;
	void* a_enviar = malloc(tamanio + sizeof(int)); 
	memcpy(a_enviar, &tamanio, sizeof(int));  
	memcpy(a_enviar + sizeof(int), mensaje, tamanio); 
	send(socket_cliente, a_enviar, tamanio + sizeof(int), 0);
	free(a_enviar);
}

char* recibir_mensaje_string(int socket_cliente){	
	int tamanio;
	recv(socket_cliente, &tamanio, sizeof(int), MSG_WAITALL);  
	char* mensaje = malloc(tamanio);
	recv(socket_cliente, mensaje, tamanio, MSG_WAITALL);

	return mensaje;
}

