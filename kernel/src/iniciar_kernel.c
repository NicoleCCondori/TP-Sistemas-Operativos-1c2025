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

    io_dict = dictionary_create();
}

void iniciar_lists()
{
    cpu_list = list_create();
    procesos_cargados = list_create();
    dispositivos_ios_conectados = list_create();
    new_list = list_create();
    ready_list = list_create();
    exec_list = list_create();
    suspended_list = list_create();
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
    pthread_mutex_init(&mutex_suspended_list, NULL);
    pthread_mutex_init(&mutex_exec_list, NULL);
    pthread_cond_init(&comenzar_planificador, NULL);
    sem_init(&signal_ready, 0, 0);
    sem_init(&signal_new, 0, 0);
    sem_init(&signal_new_from_suspended, 0, 1);
    sem_init(&signal_cpu_available, 0, 0);
    sem_init(&signal_ready_suspend, 0, 0);
}

void planificar()
{
    planificar_largo_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de largo plazo");
    planificar_corto_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de corto plazo");
    planificar_mediano_plazo();
    log_trace(kernel_logger, "Se inició la planificacion de mediano plazo");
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

void planificar_mediano_plazo()
{
    pthread_t hilo_mediano_plazo;
    pthread_create(&hilo_mediano_plazo, NULL, (void *)susp_ready, NULL);
    pthread_detach(hilo_mediano_plazo);
}

void susp_ready(void)
{
    while (1)
    {
        sem_wait(&signal_ready_suspend);
        pthread_mutex_lock(&mutex_suspended_list);
        if (list_size(suspended_list) == 0)
        {
            sem_post(&signal_new);
        }
        else
        {
            t_PCB *pcb = elegir_new_pcb_segun_algoritmo(suspended_list);
            init_pcb_memory(pcb);
        }
        pthread_mutex_unlock(&mutex_suspended_list);
    }
}

void to_ready(void) // Procesos de la cola NEW para mandarlos a READY
{
    pthread_mutex_lock(&mutex_planificador);
    pthread_cond_wait(&comenzar_planificador, &mutex_planificador); // Se espera la señal de enter
    pthread_mutex_unlock(&mutex_planificador);
    while (1)
    {
        sem_wait(&signal_new);
        pthread_mutex_lock(&mutex_suspended_list);
        if (list_size(suspended_list) == 0)
        {
            pthread_mutex_lock(&mutex_new_list);
            t_PCB *pcb = elegir_new_pcb_segun_algoritmo(new_list);
            init_pcb_memory(pcb);
            pthread_mutex_unlock(&mutex_new_list);
        }
        else
        {
            continue;
        }
        pthread_mutex_unlock(&mutex_suspended_list);
    }
}

t_PCB *max_time_in_exec()
{
    t_PCB *max_time_pcb = NULL;
    exec_list = list_sorted(exec_list, _lesser_size);
    max_time_pcb = list_get(exec_list, list_size(exec_list));

    return max_time_pcb;
}

void exec_pcb(void)
{
    while (1)
    {
        sem_wait(&signal_ready);
        t_PCB *pcb = NULL;
        switch (long_algorythm)
        {
        case SRT:
            pthread_mutex_lock(&mutex_ready_list);
            ready_list = list_sorted(ready_list, _shortest_job);
            pcb = list_remove(ready_list, 0);
            pthread_mutex_lock(&mutex_exec_list);
            t_PCB *pcb_max_time_exec = max_time_in_exec();
            // Habría que restarle la ejecución actual del proceso.
            if (estimate(pcb_max_time_exec) > estimate(pcb))
            {
                temporal_stop(pcb->MT[READY]);
                interrupt_process(pcb_max_time_exec);
                list_remove_element(exec_list, pcb_max_time_exec);
                assign_cpu(pcb);
                exec(pcb);
                list_add(exec_list, pcb);
                list_add(ready_list, pcb_max_time_exec);
                temporal_resume(pcb_max_time_exec->MT[READY]);
                pcb_max_time_exec->ME[READY]++;
            }
            else
            {
                list_add(ready_list, pcb);
            }
            pthread_mutex_unlock(&mutex_exec_list);
            pthread_mutex_unlock(&mutex_ready_list);
            break;
        default:
            sem_wait(&signal_cpu_available);
            pthread_mutex_lock(&mutex_ready_list);
            pcb = elegir_ready_pcb_segun_algoritmo_sin_desalojo();
            pthread_mutex_unlock(&mutex_ready_list);
            assign_cpu(pcb);
            exec(pcb);
            pthread_mutex_lock(&mutex_exec_list);
            list_add(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);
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

t_PCB *elegir_new_pcb_segun_algoritmo(t_list *state_list)
{
    t_PCB *pcb = NULL;
    switch (long_algorythm)
    {
    case FIFO:
        pcb = list_remove(state_list, 0);
        break;
    case PMCP:
        state_list = list_sorted(state_list, _lesser_size);
        pcb = list_remove(state_list, 0);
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