#ifndef UTILS_GLOBALS_H_
#define UTILS_GLOBALS_H_

#include "utils/hello.h"    // utilidades compartidas
#include "utils/protocolo.h"
#include "utils/server.h"
#include <commons/config.h> // commons
#include <commons/log.h>
#include <commons/string.h>
#include "kernel_tasks.h"
#include "cpu_tasks.h"
#include "tools.h"
#include <semaphore.h>
#include <string.h>
#include "tablas_paginas.h"

extern t_log *logger;
extern t_config *config;
extern t_list *process_list;
extern pthread_mutex_t mutex_process_list;


extern void* memoria_usuario;
extern bool bitmap_marcos;
extern int tamanio_memoria;
extern int tamanio_pagina;
extern int entradas_tabla;
extern int cantidad_niveles;
extern int cantidad_marcos;


void init_globals();


#endif