#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_
#include<commons/log.h>
#include<sys/socket.h>
#include <netdb.h>
#include <stdlib.h>
#include<string.h>

int crear_conexion(char *ip, char *puerto);
int esperar_cliente(t_log *logger, int server_fd);
int iniciar_servidor(t_log *logger, char *puerto_escucha);

#endif