#include "iniciar_cpu.h"

// VAR GLOBALES
t_dictionary *dict;

t_log *cpu_logger;
t_config *cpu_config;
t_config *memoria_config;

int fd_cpu_dispatch;
int fd_cpu_interrupt;
int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;

char *IP_MEMORIA;
char *PUERTO_MEMORIA;
char *IP_KERNEL;
char *PUERTO_KERNEL_DISPATCH;
char *PUERTO_KERNEL_INTERRUPT;
int ENTRADAS_TLB;
char *REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char *REEMPLAZO_CACHE;
int RETARDO_CACHE;
char *LOG_LEVEL;

uint32_t tamanio_pagina;
uint32_t cant_entradas_tabla;
uint32_t cant_niveles;

bool interrupt;
bool interrupt_signal;
bool contexto_enviado;

t_list *tlb_list;
op_algorythm algoritmo_sustitucion;
t_dictionary *alg_sustitucion_term;
uint32_t LRU_counter = 0; //sirve para el LRU

t_list *cache_list;
op_algorythm algoritmo_cache;
t_dictionary *alg_cache_term;
uint32_t clock_puntero = 0; //para los alg de la cache

pthread_mutex_t mutex_cpu;

void iniciar_cpu(uint32_t id, char* nombre_config_cpu, char* nombre_config_memo)
{   
    
    iniciar_configs(nombre_config_cpu);
    iniciar_logger(id);
    iniciar_configs_memoria(nombre_config_memo);
    iniciar_lists();
    // mostrar_configs();
    dict_memory_inst();
    algoritmo_sustitucion = (op_algorythm)dictionary_get(alg_sustitucion_term, REEMPLAZO_TLB);
    algoritmo_cache = (op_algorythm)dictionary_get(alg_cache_term, REEMPLAZO_CACHE);
    pthread_mutex_init(&mutex_cpu, NULL);
}

void iniciar_logger(uint32_t id)
{
    char* ruta = getcwd(NULL, 0);

    //nombre del archivo: "cpu_<ID>.log"
    char log_filename[64];  // Suficiente espacio
    snprintf(log_filename, sizeof(log_filename), "cpu_%u.log", id);

    cpu_logger = levantar_log(ruta, log_filename, LOG_LEVEL);
    if (cpu_logger == NULL)
    {
        perror("Algo raro paso con el log, nose pudo crear o encontrar el archivo");
        exit(EXIT_FAILURE);
    }
    free(ruta);
}

void iniciar_configs(char* nombre_config)
{
    char* cwd = getcwd(NULL, 0);
    cpu_config = levantar_config(cwd, nombre_config);

    IP_MEMORIA = config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(cpu_config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_string_value(cpu_config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_string_value(cpu_config, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB = config_get_int_value(cpu_config, "ENTRADAS_TLB");
    REEMPLAZO_TLB = config_get_string_value(cpu_config, "REEMPLAZO_TLB");
    ENTRADAS_CACHE = config_get_int_value(cpu_config, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE = config_get_string_value(cpu_config, "REEMPLAZO_CACHE");
    RETARDO_CACHE = config_get_int_value(cpu_config, "RETARDO_CACHE");
    LOG_LEVEL = config_get_string_value(cpu_config, "LOG_LEVEL");

    free(cwd);
}

void mostrar_configs()
{

    log_info(cpu_logger, "IP_MEMORIA: %s", IP_MEMORIA);
    log_info(cpu_logger, "PUERTO_MEMORIA: %s", PUERTO_MEMORIA);
    log_info(cpu_logger, "IP_KERNEL: %s", IP_KERNEL);
    log_info(cpu_logger, "PUERTO_KERNEL_DISPATCH: %s", PUERTO_KERNEL_DISPATCH);
    log_info(cpu_logger, "PUERTO_KERNEL_INTERRUPT: %s", PUERTO_KERNEL_INTERRUPT);
    log_info(cpu_logger, "ENTRADAS_TLB: %i", ENTRADAS_TLB);
    log_info(cpu_logger, "REEMPLAZO_TLB: %s", REEMPLAZO_TLB);
    log_info(cpu_logger, "ENTRADAS_CACHE: %i", ENTRADAS_CACHE);
    log_info(cpu_logger, "REEMPLAZO_CACHE: %s", REEMPLAZO_CACHE);
    log_info(cpu_logger, "RETARDO_CACHE: %i", RETARDO_CACHE);
    log_info(cpu_logger, "LOG_LEVEL: %s", LOG_LEVEL);
}

char* concatenar_ruta(const char* path, const char* filename, const char* extension) {
    size_t length = strlen("../memoria/") + strlen(filename) + strlen(extension) + 1;
    char* result = malloc(length);
    snprintf(result, length, "../memoria/%s%s", filename, extension);
    return result;
}

void iniciar_configs_memoria(char* nombre_config_memo) // me sirve para traducir la direccion logica a fisica
{
    char* cwd = getcwd(NULL, 0); // Ruta actual
    char* ruta_config = concatenar_ruta(cwd, nombre_config_memo, ".config");

    memoria_config = config_create(ruta_config);
    if (memoria_config == NULL) {
        fprintf(stderr, "No se pudo cargar la config de Memoria desde <%s>\n", ruta_config);
        exit(EXIT_FAILURE);
    }
    tamanio_pagina = config_get_int_value(memoria_config, "TAM_PAGINA");
    log_info(cpu_logger, "DEBUG: tamanio pagina = %u", tamanio_pagina);
    cant_entradas_tabla = config_get_int_value(memoria_config, "ENTRADAS_POR_TABLA");
    log_info(cpu_logger, "DEBUG: cant_entradas = %u", cant_entradas_tabla);
    cant_niveles = config_get_int_value(memoria_config, "CANTIDAD_NIVELES");
    log_info(cpu_logger, "DEBUG: cant_niveles = %u", cant_niveles);

    free(cwd);
    free(ruta_config);
}

void iniciar_lists()
{
    tlb_list = list_create();
    cache_list = list_create();
}

void conectar_kernel_dispatch(uint8_t id)
{
    // Cliente CPU a kernel_dispatch
    log_debug(cpu_logger, "Intento de conexion con kernel_dispatch...");

    fd_kernel_dispatch = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    send_handshake(cpu_logger, fd_kernel_dispatch, "CPU -> KERNEL_DISPATCH", CPU_DISPATCH);
    log_debug(cpu_logger, "Voy a enviar el id a kernel_dispatch...");
    send(fd_kernel_dispatch, &id, SIZEOF_UINT8, 0);

    // hilo para conectarse con Kernel Dispatch / atender
    pthread_t hilo_kernel_dispatch;
    pthread_create(&hilo_kernel_dispatch, NULL, (void *)cpu_escucha_kernel_dispatch, &fd_kernel_dispatch);
    pthread_detach(hilo_kernel_dispatch);

    uint8_t flag;
    recv(fd_kernel_dispatch, &flag, SIZEOF_UINT8, 0);
}

void conectar_kernel_interrupt(uint8_t id)
{
    // Cliente CPU a kernel_interrupt
    log_debug(cpu_logger, "Intento de conexion con kernel_interrupt...");
    fd_kernel_interrupt = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    send_handshake(cpu_logger, fd_kernel_interrupt, "CPU -> KERNEL_INTERRUPT", CPU_INTERRUPT);

    log_debug(cpu_logger, "Voy a enviar el id a kernel_Interrupt...");
    uint8_t id_send = id;
    send(fd_kernel_interrupt, &id_send, SIZEOF_UINT8, 0);
    // hilo para conectarse con Kernel Interrupt / atender
    pthread_t hilo_kernel_interrupt;
    pthread_create(&hilo_kernel_interrupt, NULL, (void *)cpu_escucha_kernel_interrupt, &fd_kernel_interrupt);
    pthread_detach(hilo_kernel_interrupt);
}

void dict_memory_inst()
{
    dict = dictionary_create();

    // Peticiones de ejecución
    dictionary_put(dict, "NOOP", (int *)OP_NOOP);
    dictionary_put(dict, "WRITE", (int *)OP_WRITE_MEM);
    dictionary_put(dict, "READ", (int *)OP_READ_MEM);
    dictionary_put(dict, "GOTO", (int *)OP_GOTO);
    dictionary_put(dict, "IO", (int *)OP_IO);
    dictionary_put(dict, "INIT_PROC", (int *)OP_INIT_PROC);
    dictionary_put(dict, "DUMP_MEMORY", (int *)OP_DUMP_MEMORY);
    dictionary_put(dict, "EXIT", (int *)OP_EXIT);

    alg_sustitucion_term = dictionary_create();
    dictionary_put(alg_sustitucion_term, "FIFO", (int *)FIFO);
    dictionary_put(alg_sustitucion_term, "LRU", (int *)LRU);

    alg_cache_term = dictionary_create();
    dictionary_put(alg_cache_term, "CLOCK", (int *)CLOCK);
    dictionary_put(alg_cache_term, "CLOCK-M", (int *)CLOCK_M);
}

void retardo_cache()
{
    usleep((useconds_t)config_get_int_value(cpu_config, "RETARDO_CACHE") * 1000);
}

void liberar_cpu()
{
    log_destroy(cpu_logger);

    config_destroy(cpu_config);
    config_destroy(memoria_config);

    dictionary_destroy(dict);
    dictionary_destroy(alg_sustitucion_term);
    dictionary_destroy(alg_cache_term);

    pthread_mutex_destroy(&mutex_cpu);

    list_destroy(tlb_list);
    list_destroy(cache_list);
}
