#include "iniciar_kernel.h"

t_list *cpu_list;

void iniciar_kernel()
{
    iniciar_configs();
    iniciar_logger();
    // mostrar_configs();
    iniciar_lists();
    iniciar_semaforos();
    iniciar_dicts();
    short_algorythm = (op_algorythm)dictionary_get(short_term_algorythm, ALGORITMO_PLANIFICACION);
    long_algorythm = (op_algorythm)dictionary_get(long_term_algorythm, ALGORITMO_COLA_NEW);
}

void iniciar_dicts()
{
    long_term_algorythm = dictionary_create();

    dictionary_put(long_term_algorythm, "PMCP", (int *)PMCP);
    dictionary_put(long_term_algorythm, "FIFO", (int *)FIFO);

    short_term_algorythm = dictionary_create();
    dictionary_put(short_term_algorythm, "FIFO", (int *)FIFO);
    dictionary_put(short_term_algorythm, "SJF", (int *)SJF);
    dictionary_put(short_term_algorythm, "SRT", (int *)SRT);
}

void iniciar_lists()
{
    cpu_list = list_create();
    procesos_cargados = list_create();
    dispositivos_ios_conectados = list_create();
    new_list = list_create();
    ready_list = list_create();
    exec_list = list_create();
}

void iniciar_logger()
{
    kernel_logger = levantar_log(getcwd(NULL, 0), "kernel", config_get_string_value(kernel_config, "LOG_LEVEL"));
}

void iniciar_configs()
{
    kernel_config = levantar_config(getcwd(NULL, 0), "kernel");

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

void iniciar_semaforos()
{
    pthread_mutex_init(&mutex_lista_ios, NULL);
    pthread_mutex_init(&mutex_planificador, NULL);
    pthread_mutex_init(&mutex_new_list, NULL);
    pthread_mutex_init(&mutex_ready_list, NULL);
    pthread_cond_init(&comenzar_planificador, NULL);
    sem_init(&signal_ready, 0, 0);
    sem_init(&signal_new, 0, 0);
    sem_init(&signal_cpu_available, 0, 0);
}

void planificar()
{
    planificar_largo_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de largo plazo");
    planificar_corto_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de corto plazo");
    planificar_mediano_plazo();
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
    pthread_mutex_lock(&mutex_planificador);
    pthread_cond_wait(&comenzar_planificador, &mutex_planificador); // Se espera la señal de enter
    pthread_mutex_unlock(&mutex_planificador);
    while (1)
    {
        sem_wait(&signal_new);
        pthread_mutex_lock(&mutex_new_list);
        t_PCB *pcb = elegir_new_pcb_segun_algoritmo();
        init_pcb_memory(pcb);
        pthread_mutex_unlock(&mutex_new_list);
    }
}

void exec_pcb()
{
    while (1)
    {
        sem_wait(&signal_cpu_available); // Lo pongo acá por ahora para que no rompa
        t_PCB *pcb = NULL;
        switch (long_algorythm)
        {
        case SRT:
            // Evaluar condiciones de cuándo replanificar o se ve si se replanifica
            //  cada evento que pueda cambiar la decisión óptima:
            // llegada de nuevos procesos a ready desde new, blocked, o suspended,
            // además de cuando termina un proceso
            // Hace falta tener una lista de procesos en exec para llevarla a cabo.
            sem_wait(&signal_ready_process);
            pthread_mutex_lock(&mutex_ready_list);
            pthread_mutex_lock(&mutex_new_list);
            ready_list = list_sorted(ready_list, _shortest_job);
            pcb = list_remove(new_list, 0);
            pthread_mutex_unlock(&mutex_ready_list);
            pthread_mutex_unlock(&mutex_new_list);
            pthread_mutex_lock(&mutex_exec_list);
            int max_time = 0;
            max_time = exec_max_time();
            if (max_time > estimate(pcb))
            {
                
            }
            pthread_mutex_unlock(&mutex_exec_list);
            break;
        default:
            sem_wait(&signal_cpu_available);
            pthread_mutex_lock(&mutex_ready_list);
            pcb = elegir_ready_pcb_segun_algoritmo_sin_desalojo();
            pthread_mutex_unlock(&mutex_ready_list);
            assign_cpu(pcb);
            exec(pcb);
            break;
        }
    }
}

int estimate(t_PCB *pcb)
{
    // Falta la primera estimación en el enunciado
    return ALFA * pcb->last_exec_time + (1 - ALFA) * pcb->prior_estimation;
}

bool _lesser_size(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return pcb_a->size < pcb_b->size;
}

bool _shortest_job(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return estimate(pcb_a) < estimate(pcb_b);
}

t_PCB *elegir_new_pcb_segun_algoritmo()
{
    t_PCB *pcb = NULL;
    switch (long_algorythm)
    {
    case FIFO:
        pcb = list_remove(new_list, 0);
        break;
    case PMCP:
        new_list = list_sorted(new_list, _lesser_size);
        pcb = list_remove(new_list, 0);
        break;
    default:
        log_error(kernel_logger, "Cargó mal el algoritmo a elegir");
        abort();
        break;
    }

    return pcb;
}

t_PCB *elegir_ready_pcb_segun_algoritmo_sin_desalojo()
{
    t_PCB *pcb = NULL;

    switch (long_algorythm)
    {
    case FIFO:
        pcb = list_remove(ready_list, 0);
        break;
    case SJF:
        ready_list = list_sorted(ready_list, _shortest_job);
        pcb = list_remove(ready_list, 0);
        break;
    default:
        log_error(kernel_logger, "Cargó mal el algoritmo a elegir");
        abort();
        break;
    }

    return pcb;
}