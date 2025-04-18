#ifndef IO_MAIN_H_
#define IO_MAIN_H_


#include "io_utils.h"  //mejor llamarla utils o globals
#include "iniciar_io.h"
#include "crear_conexion.h"
#include "atender_kernel.h"


char* obtener_nombre_io(char* argumento);

//NOTA: cada variable que necesite declarar tambien debo hacerlo tambien 
//en io_globals.hdeclarandola previamente como extern

char* nombre_io;
//VAR GLOBALES

t_log* io_logger;
t_config* io_config;

int fd_io;
int fd_kernel;


char* IP_KERNEL;
char* PUERTO_KERNEL;
char* LOG_LEVEL;

# endif