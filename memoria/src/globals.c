#include"../include/globals.h"

t_config *config;
t_log *logger;
t_list *process_list;
pthread_mutex_t mutex_process_list;
pthread_mutex_t mutex_swapfile;
pthread_mutex_t mutex_bitmap_marcos;
pthread_mutex_t mutex_memoria_usuario;

swap_admin_t swap_admin;
void* memoria_usuario = NULL;
t_bitarray* bitmap_marcos = NULL;
int tamanio_memoria = 0;
int tamanio_pagina = 0;
int entradas_tabla = 0;
int cantidad_niveles = 0;
int cantidad_marcos = 0;
char* path_swapfile =  NULL;
char* dump_path = NULL;

void init_globals(char* nombre_config){

    char *cwd = getcwd(NULL,0);
    config = levantar_config(cwd, nombre_config);
    logger = levantar_log(cwd, "memoria", config_get_string_value(config,"LOG_LEVEL"));
    free(cwd);
    process_list = list_create();

    tamanio_memoria = config_get_int_value(config, "TAM_MEMORIA");
    tamanio_pagina = config_get_int_value(config, "TAM_PAGINA");
    entradas_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    cantidad_niveles = config_get_int_value(config, "CANTIDAD_NIVELES");
    path_swapfile = config_get_string_value(config, "PATH_SWAPFILE");
    dump_path = strdup(config_get_string_value(config, "DUMP_PATH"));

    iniciar_memoria_usuario();
    iniciar_swap();
    // MUTEX
    pthread_mutex_init(&mutex_process_list, NULL);
    pthread_mutex_init(&mutex_swapfile, NULL);
    pthread_mutex_init(&mutex_bitmap_marcos, NULL);
    pthread_mutex_init(&mutex_memoria_usuario,NULL);
}