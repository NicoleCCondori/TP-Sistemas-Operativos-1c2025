#include"../include/globals.h"

t_config *config;
t_log *logger;
t_list *process_list;
pthread_mutex_t mutex_process_list;
pthread_mutex_t mutex_swapfile;
pthread_mutex_t mutex_bitmap_marcos;
pthread_mutex_t mutex_memoria_usuario;

void init_globals(){
    config = levantar_config(getcwd(NULL,0), "memoria");
    logger = levantar_log(getcwd(NULL,0), "memoria", config_get_string_value(config,"LOG_LEVEL"));
    process_list = list_create();

    tamanio_memoria = config_get_int_value(config, "TAM_MEMORIA");
    tamanio_pagina = config_get_int_value(config, "TAM_PAGINA");
    entradas_tabla = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    cantidad_niveles = config_get_int_value(config, "CANTIDAD_NIVELES");
    path_swapfile = config_get_string_value(config, "PATH_SWAPFILE");
    dump_path = strdup(config_get_string_value(config, "DUMP_PATH"));

    
    // MUTEX
    pthread_mutex_init(&mutex_process_list, NULL);
    pthread_mutex_init(&mutex_swapfile, NULL);
    pthread_mutex_init(&mutex_bitmap_marcos, NULL);
    pthread_mutex_init(&mutex_memoria_usuario,NULL);
}