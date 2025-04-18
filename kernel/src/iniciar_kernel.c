#include "iniciar_kernel.h"

t_list *cpu_list;

void iniciar_kernel()
{
    iniciar_logger();
    iniciar_configs();
    mostrar_configs();
    iniciar_lists();
    iniciar_semaforos();
    //SE PODRIA INICIAR LAS ESTRUCTURAS DE LAS LISTAS DE CADA ESTADO
}

void iniciar_lists()
{
    cpu_list = list_create();
    dispositivos_ios_conectados = list_create();
    new_list = list_create();
    ready = list_create();
    exec_list = list_create() :
}

void iniciar_logger()
{
    kernel_logger = log_create("cliente.log", "LOGGER_KERNEL", true, LOG_LEVEL_INFO);
    if (kernel_logger == NULL)
    {
        perror("ERROR: No se pudo crear o encontrar el archivo.");
        exit(EXIT_FAILURE);
    }
}

void iniciar_configs()
{
    kernel_config = config_create("/home/utnso/tp-2025-1c-Ya-fue-compila/kernel/kernel.config");

    if (kernel_config == NULL)
    {
        // No se pudo crear el config, terminemos el programa
        perror("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);
    }

    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(kernel_config, "ALGORITMO_PLANIFICACION");
    ALGORITMO_COLA_NEW = config_get_string_value(kernel_config, "ALGORITMO_COLA_NEW");
    ALFA = config_get_double_value(kernel_config, "ALFA"); // CHEQUEAR A FUTURO SI CONVIENE QUE SEA INT, SINO CAMBIAR Y DEJAR TODO STRING
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");
}

void mostrar_configs()
{
    log_info(kernel_logger, "IP_MEMORIA: %s", IP_MEMORIA);
    log_info(kernel_logger, "PUERTO_MEMORIA: %s", PUERTO_MEMORIA);
    log_info(kernel_logger, "PUERTO_ESCUCHA_DISPATCH: %s", PUERTO_ESCUCHA_DISPATCH);
    log_info(kernel_logger, "PUERTO_ESCUCHA_INTERRUPT: %s", PUERTO_ESCUCHA_INTERRUPT);
    log_info(kernel_logger, "PUERTO_ESCUCHA_IO: %s", PUERTO_ESCUCHA_IO);
    log_info(kernel_logger, "ALGORITMO_PLANIFICACION: %s", ALGORITMO_PLANIFICACION);
    log_info(kernel_logger, "ALGORITMO_COLA_NEW: %s", ALGORITMO_COLA_NEW);
    log_info(kernel_logger, "ALFA: %f", ALFA);
    log_info(kernel_logger, "TIEMPO_SUSPENSION: %i", TIEMPO_SUSPENSION);
    log_info(kernel_logger, "LOG_LEVEL: %s", LOG_LEVEL);
}


void iniciar_semaforos(){
    pthread_mutex_init(&mutex_lista_ios, NULL);
}

void planificar()
{
    planificar_largo_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de largo plazo");
    planificar_corto_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de corto plazo");
}

void planificar_largo_plazo()
{
    pthread_t hilo_cola_new;
    pthread_create(&hilo_cola_new, NULL, (void *)to_ready, NULL);
    pthread_detach(hilo_cola_new);
}

void planificar_corto_plazo()
{
    pthread_t hilo_corto_plazo;
    pthread_create(&hilo_corto_plazo, NULL, (void *)exec_pcb, NULL);
    pthread_detach(hilo_corto_plazo);
}

void to_ready(void) // Procesos de la cola NEW para mandarlos a READY
{
    while (1)
    {
        pthread_mutex_lock(&mutex_planificador);
        pthread_cond_wait(&comenzar_planificador, &mutex_planificador);
        pthread_mutex_unlock(&mutex_planificador);
        // INTENTA CREAR EL PROCESO QUE ENCUENTRE EN LA COLA
        t_PCB 
    }
}

void exec_pcb()
{
    while (1)
    {

        // CONTADOR INDICANDO QUE HAYA UN PROCESO EN LA COLA DE READY

        // CONTADOR INDICANDO QUE HAYA UNA CPU LIBRE

        // SELECCIONAR ALGUNA CPU LIBRE

        // MANDAR A ESA CPU ELEGIDA A EJECUTAR EL PROCESO POR DISPATCH

        // SE AGREGA EL PROCESO A UNA LISTA DE EXEC
    }
}
