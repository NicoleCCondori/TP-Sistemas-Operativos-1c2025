#ifndef UTILS_SERVER_H_
#define UTILS_SERVER_H_
#include <commons/log.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <commons/error.h>
#include "protocolo.h"

int crear_conexion(char *ip, char *puerto);
int esperar_cliente(t_log *logger, int server_fd);
int iniciar_servidor(t_log *logger, char *puerto_escucha);
/**
 * @brief Atiende la conexión de manera concurrente levantando un hilo.
 * @param client_fd puntero al file_descriptor usado para la conexión.
 * @param func función que va a ser ejecutada por el hilo levantado.
 */
void atender_cliente(int *client_fd, void *(*func)(void *));
void enviar_paquete(t_paquete *paquete, int socket_cliente);
t_paquete *crear_paquete(int codigo);

#endif