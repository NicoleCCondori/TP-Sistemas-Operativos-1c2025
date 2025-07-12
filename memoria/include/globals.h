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
#include "manejo_swap.h"
#include <commons/bitarray.h>
#include <commons/temporal.h>

extern t_log *logger;
extern t_config *config;
extern t_list *process_list;
extern pthread_mutex_t mutex_process_list;
extern pthread_mutex_t mutex_swapfile;
extern pthread_mutex_t mutex_bitmap_marcos;
extern pthread_mutex_t mutex_memoria_usuario;



typedef struct{
    char* path_swap;
    FILE* archivo_swap;
    int tam_pagina;
    int cant_marcos;
    
    char* bitmap_swap_buffer;
    t_bitarray* bitmap_swap;

} swap_admin_t;

extern swap_admin_t swap_admin;
extern void* memoria_usuario;
extern t_bitarray* bitmap_marcos;
extern int tamanio_memoria;
extern int tamanio_pagina;
extern int entradas_tabla;
extern int cantidad_niveles;
extern int cantidad_marcos;
extern char* path_swapfile;
extern char* dump_path;


void init_globals(char*);


#endif