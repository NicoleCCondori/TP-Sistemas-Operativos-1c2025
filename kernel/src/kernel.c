#include <kernel.h>

void liberar_memoria();
void cpu_destroyer();
void pcb_destroyer();

int main(int argc, char *argv[])
{
    if (argc < 4)
    {
        fprintf(stderr, "Uso: %s <archivo_pseudocodigo> <tamanio_proceso> <archivo_config>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *nombre_archivo_pseudocodigo = argv[1];
    int tamanio_proceso = atoi(argv[2]);
    char *nombre_config = argv[3];
    cant_proc = -1;

    // Armar ruta del pseudocódigo
    // char *ruta_pseudocodigo = armar_ruta_pseudocodigo(nombre_archivo_pseudocodigo);

    iniciar_kernel(nombre_config);

    // char *path = "/home/utnso/Desktop/tp-2025-1c-Ya-fue-compila/kernel/test.txt";
    // int size = 256;
    t_PCB *new_pcb = init_process(nombre_archivo_pseudocodigo, tamanio_proceso);

    list_add(new_list, new_pcb);
    sem_post(&signal_new);

    // Arrancar los planificadores
    planificar();

    // INICIALIZAR HILOS PARA QUE SE CONECTEN TODOS
    iniciar_servidores_kernel();
    char *enter = readline("> "); // SE QUEDA ESPERANDO UN ENTER
                                  /*     pthread_mutex_t mutex_planificador = PTHREAD_MUTEX_INITIALIZER;
                                      pthread_cond_t comenzar_planificador = PTHREAD_COND_INITIALIZER; */
    pthread_mutex_lock(&mutex_planificador);
    pthread_cond_signal(&comenzar_planificador);
    pthread_mutex_unlock(&mutex_planificador);

    char *final = readline("> "); // Readline para que no se termine el programa

    liberar_memoria();
    free(enter);
    free(final);
    return 0;
}

void liberar_memoria()
{
    // liberar CPUs
    // pthread_mutex_destroy(&mutex_lista_cpu);
    list_destroy_and_destroy_elements(cpu_list, cpu_destroyer);
   // list_destroy_and_destroy_elements(procesos_cargados, pcb_destroyer);

    config_destroy(kernel_config);
    log_destroy(kernel_logger);

    // list_destroy(cpu_list);
    // list_destroy(procesos_cargados);
    list_destroy(dispositivos_ios_conectados);
    list_destroy(new_list);
    list_destroy(ready_list);
    list_destroy(exec_list);
    list_destroy(suspended_list);

    dictionary_destroy(io_dict);
    dictionary_destroy(long_term_algorythm);
    dictionary_destroy(short_term_algorythm);
}

void cpu_destroyer(void *ptr)
{
    t_CPU *cpu = (t_CPU *)ptr;
    close(*cpu->dispatch_fd);
    close(*cpu->interrupt_fd);
    if (cpu->dispatch_fd != NULL)
        free(cpu->dispatch_fd);
    if (cpu->interrupt_fd != NULL)
        free(cpu->interrupt_fd);
    if (cpu != NULL)
        free(cpu);
}

void pcb_destroyer(void *ptr)
{
    t_PCB *pcb = (t_PCB *)pcb;

    for (int i = 0; i < CANT_ESTADOS; i++)
    {
        temporal_destroy(pcb->MT[i]);
    }
    temporal_destroy(pcb->exec_time);

    if (pcb->file_path != NULL)
        free(pcb->file_path);
    if (pcb != NULL)
        free(pcb);
    // destruir_pcb(pcb);
}