#ifndef IO_UTILS_H_
#define IO_UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <utils/hello.h>     //(mejor cambiar nombre)por makefile se buscan .h a partir de /src
#include <utils/protocolo.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/server.h>


//Struct para los mensajes recibidos
typedef struct {
    int pid;
    int tiempo;
} t_instruccion_io;

extern  char* nombre_io;


extern t_log* io_logger;
extern t_config* io_config;

extern int fd_io;
extern int fd_kernel;


extern char* IP_KERNEL;
extern char* PUERTO_KERNEL;
extern char* LOG_LEVEL;

#endif