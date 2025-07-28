#include "iniciar_kernel.h"

t_list *cpu_list;

void iniciar_kernel(char *nombre_config)
{
    iniciar_configs(nombre_config);
    iniciar_logger();
    iniciar_lists();
    iniciar_semaforos();
    iniciar_dicts();
    short_algorythm = (op_algorythm)dictionary_get(short_term_algorythm, ALGORITMO_CORTO_PLAZO);
    long_algorythm = (op_algorythm)dictionary_get(long_term_algorythm, ALGORITMO_LARGO_PLAZO);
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
    char *cwd = getcwd(NULL, 0);
    kernel_logger = levantar_log(cwd, "kernel", config_get_string_value(kernel_config, "LOG_LEVEL"));

    free(cwd);
}

void iniciar_configs(char *nombre_config)
{
    char *cwd = getcwd(NULL, 0);

    kernel_config = levantar_config(cwd, nombre_config);
    free(cwd);
    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");
    ALGORITMO_LARGO_PLAZO = config_get_string_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALGORITMO_CORTO_PLAZO = config_get_string_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALFA = config_get_double_value(kernel_config, "ALFA"); // CHEQUEAR A FUTURO SI CONVIENE QUE SEA INT, SINO CAMBIAR Y DEJAR TODO STRING
    ESTIMACION_INICIAL = config_get_int_value(kernel_config, "ESTIMACION_INICIAL");
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");
}

void iniciar_semaforos()
{
    pthread_mutex_init(&mutex_lista_cpu, NULL);
    pthread_mutex_init(&mutex_lista_ios, NULL);
    pthread_mutex_init(&mutex_planificador, NULL);
    pthread_mutex_init(&mutex_new_list, NULL);
    pthread_mutex_init(&mutex_ready_list, NULL);
    pthread_mutex_init(&mutex_suspended_list, NULL);
    pthread_mutex_init(&mutex_exec_list, NULL);
    pthread_mutex_init(&mutex_procesos_cargados, NULL);
    pthread_cond_init(&comenzar_planificador, NULL);
    sem_init(&signal_ready, 0, 0);
    sem_init(&signal_new, 0, 0);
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

        if (list_is_empty(suspended_list))
        {
            pthread_mutex_unlock(&mutex_suspended_list);

            pthread_mutex_lock(&mutex_new_list);
            if (!list_is_empty(new_list))
            {
                pthread_mutex_unlock(&mutex_new_list);
                sem_post(&signal_new);
            }
            else
            {
                pthread_mutex_unlock(&mutex_new_list);
            }
        }
        else
        {
            // Hay procesos en suspended_list que pueden ser traídos a memoria
            t_PCB *pcb = elegir_new_pcb_segun_algoritmo(&suspended_list);
            pthread_mutex_lock(&mutex_new_list);
            init_pcb_memory(pcb);
            pthread_mutex_unlock(&mutex_new_list);
            pthread_mutex_unlock(&mutex_suspended_list);
        }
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
        pthread_mutex_lock(&mutex_new_list);
        if (list_size(suspended_list) == 0 && list_size(new_list) > 0)
        {
            t_PCB *pcb = elegir_new_pcb_segun_algoritmo(&new_list);
            init_pcb_memory(pcb);
        }
        else
        {
            (void)0;
        }
        pthread_mutex_unlock(&mutex_new_list);
        pthread_mutex_unlock(&mutex_suspended_list);
    }
}
/*
t_PCB *max_time_in_exec()
{
    if(list_is_empty(exec_list)){
        return NULL;
    }

    t_PCB *max_time_pcb = NULL;
    exec_list = list_sorted(exec_list, _lesser_size);
    // max_time_pcb = list_get(exec_list, list_size(exec_list));
    max_time_pcb = list_get(exec_list, list_size(exec_list) - 1);

    return max_time_pcb;
}
*/
int remaining_time(t_PCB *pcb)
{
    /*  double estimacion_total;

      if (pcb->ME[EXEC] == 0)
      {
          estimacion_total = ESTIMACION_INICIAL;
      }
      else
      {
          //estimacion_total = ALFA * pcb->last_exec_time + (1.0 - ALFA) * pcb->prior_estimation;
          estimacion_total = pcb->prior_estimation;
      }
  */
    // double ejecutado = temporal_gettime(pcb->exec_time);
    double restante = pcb->prior_estimation - temporal_gettime(pcb->exec_time);

    return (int)fmax(0, restante);
}

bool _mayor_remaining(void *a, void *b)
{
    return remaining_time((t_PCB *)a) > remaining_time((t_PCB *)b);
}

void *max_time_in_exec(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return remaining_time(pcb_a) >= remaining_time(pcb_b) ? pcb_a : pcb_b;
}

void exec_pcb(void)
{
    while (1)
    {
        sem_wait(&signal_ready);
        t_PCB *pcb = NULL;
        switch (short_algorythm)
        {
        case SRT:
            log_debug(kernel_logger, "Hubo replanif.");

            pthread_mutex_lock(&mutex_ready_list);
            if (list_is_empty(ready_list))
            {
                pthread_mutex_unlock(&mutex_ready_list);
                log_debug(kernel_logger, "No hay procesos en READY. Se salta ciclo de planificación.");
                break;
            }
            /*  ready_list = list_sorted(ready_list, _shortest_job);
             pcb = list_remove(ready_list, 0); */
            pcb = list_get_minimum(ready_list, _min_job);
            list_remove_element(ready_list, pcb);
            pthread_mutex_lock(&mutex_exec_list);

            pthread_mutex_lock(&mutex_lista_cpu);
            t_CPU *cpu_libre = get_free_cpu();
            // pthread_mutex_unlock(&mutex_lista_cpu);

            if (cpu_libre != NULL) // Si hay una CPU libre lo asigno de una
            {
                log_info(kernel_logger, "Hubo replanif.");

                // pthread_mutex_lock(&mutex_lista_cpu);
                pcb->exec_info.dispatch_fd = cpu_libre->dispatch_fd;
                pcb->exec_info.interrupt_fd = cpu_libre->interrupt_fd;
                pcb->exec_info.ID = cpu_libre->ID;
                cpu_libre->pid_actual = pcb->PID;
                pthread_mutex_unlock(&mutex_lista_cpu);

                list_add(exec_list, pcb);
                // pthread_mutex_unlock(&mutex_exec_list);

                exec(pcb);
            }
            // Si hay un proceso con menor tiempo de exec.
            else
            {

                t_PCB *pcb_max_time_exec = list_get_maximum(exec_list, max_time_in_exec);

                // t_PCB *pcb_max_time_exec = list_get_maximum(exec_list, max_time_in_exec);
                if (pcb_max_time_exec == NULL)
                {
                    log_debug(kernel_logger, "pcb nulo");
                }

                log_debug(kernel_logger, "PCB EN CPU: %d", pcb_max_time_exec->PID);

                // log_info(kernel_logger,"proc1: %d - proc2: %d", pcb->PID, pcb_max_time_exec->PID);
                log_debug(kernel_logger, "estimacion max:%d - estimacion nuevo: %d", remaining_time(pcb_max_time_exec), remaining_time(pcb));
                if (remaining_time(pcb_max_time_exec) > remaining_time(pcb))
                {
                    log_debug(kernel_logger, "estimacion max:%d - estimacion nuevo: %d", remaining_time(pcb_max_time_exec), remaining_time(pcb));

                    interrupt_process(pcb, pcb_max_time_exec);
                    list_add(ready_list, pcb);

                    /* list_remove_element(exec_list, pcb_max_time_exec);
                    assign_cpu(pcb);
                    exec(pcb);
                    list_add(exec_list, pcb);
                    list_add(ready_list, pcb_max_time_exec); */
                    pthread_mutex_unlock(&mutex_lista_cpu);
                }
                else
                {

                    list_add(ready_list, pcb);
                    pthread_mutex_unlock(&mutex_lista_cpu);
                }
            }
            pthread_mutex_unlock(&mutex_exec_list);
            pthread_mutex_unlock(&mutex_ready_list);
            break;
        default: // Es un FIFO o SJF
            sem_wait(&signal_cpu_available);
            pthread_mutex_lock(&mutex_ready_list);
            pcb = elegir_ready_pcb_segun_algoritmo_sin_desalojo();
            pthread_mutex_unlock(&mutex_ready_list);

            if (pcb == NULL)
            {
                log_warning(kernel_logger, "No se pudo asignar CPU porque no hay PCB disponible.");
                break;
            }

            assign_free_cpu(pcb);

            // log_warning(kernel_logger, "cpu libre asignada: %d  A  proceso:%d", pcb->exec_info.ID, pcb->PID);

            exec(pcb);
            pthread_mutex_lock(&mutex_exec_list);
            list_add(exec_list, pcb);
            pthread_mutex_unlock(&mutex_exec_list);
            break;
        }
    }
}

void *_min_size_(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return pcb_a->size <= pcb_b->size ? pcb_a : pcb_b;
}

bool _lesser_size(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return pcb_a->size < pcb_b->size;
}

void *_min_job(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    return remaining_time(pcb_a) <= remaining_time(pcb_b) ? pcb_a : pcb_b;
}

bool _shortest_job(void *a, void *b)
{
    t_PCB *pcb_a = (t_PCB *)a;
    t_PCB *pcb_b = (t_PCB *)b;

    // return estimate(pcb_a) < estimate(pcb_b);
    return remaining_time(pcb_a) < remaining_time(pcb_b);
}

t_PCB *elegir_new_pcb_segun_algoritmo(t_list **state_list)
{
    t_PCB *pcb = NULL;
    switch (long_algorythm)
    {
    case FIFO:
        pcb = list_remove(*state_list, 0);
        break;
    case PMCP:
        /* *state_list = list_sorted(*state_list, _lesser_size);
        pcb = list_remove(*state_list, 0);
 */
        pcb = list_get_minimum(*state_list, _min_size_);
        list_remove_element(*state_list, pcb);
        break;
    default:
        log_error(kernel_logger, "Cargó mal el algoritmo de largo plazo");
        abort();
        break;
    }

    return pcb;
}

t_PCB *elegir_ready_pcb_segun_algoritmo_sin_desalojo()
{
    t_PCB *pcb = NULL;

    if (list_is_empty(ready_list))
    {
        log_error(kernel_logger, "Intento de planificar, pero la ready_list está vacía.");
        return NULL;
    }

    switch (short_algorythm)
    {
    case FIFO:
        pcb = list_remove(ready_list, 0);
        break;
    case SJF:
        pcb = list_get_minimum(ready_list, _min_job);
        list_remove_element(ready_list, pcb);
        break;
    default:
        log_error(kernel_logger, "Cargó mal el algoritmo de corto plazo");
        abort();
        break;
    }

    return pcb;
}

t_list *exec_list_sin_interrupcion()
{
    t_list *pcbs_filtrados = list_create();

    for (int i = 0; i < list_size(cpu_list); i++)
    {
        t_CPU *cpu = list_get(cpu_list, i);

        if (cpu->pid_siguiente == -1)
        {
            int pid_exec = cpu->pid_actual;
            if (pid_exec != -1)
            {
                t_PCB *pcb_exec = get_pcb_pid(pid_exec);
                if (pcb_exec != NULL)
                {
                    list_add(pcbs_filtrados, pcb_exec);
                }
            }
        }
    }

    return pcbs_filtrados;
}