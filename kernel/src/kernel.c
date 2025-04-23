#include <kernel.h>

int main(int argc, char *argv[])
{
    // descomentar para entrega

    // if (argc!=3){
    //     fprintf(stderr, "Error: faltan argumentos.");
    //     return EXIT_FAILURE;
    // }
    iniciar_kernel();

    char *path = "/home/utnso/Desktop/tp-2025-1c-Ya-fue-compila/kernel/test.txt";
    int size = 256;
    t_PCB *new_pcb = init_process(path, size);
    new_pcb->PID = 0;

    list_add(procesos_cargados, new_pcb);
    list_add(new_list, new_pcb);
    temporal_resume(new_pcb->MT[NEW]);
    new_pcb->ME[NEW]++;
    // Log obligatorio
    log_info(kernel_logger, "## (<%d>) Se crea el proceso - Estado: NEW", new_pcb->PID);
    sem_post(&signal_new);

    // Arrancar los planificadores
    planificar();

    // INICIALIZAR HILOS PARA QUE SE CONECTEN TODOS
    iniciar_servidores_kernel();
    readline("> "); // SE QUEDA ESPERANDO UN ENTER
                    /*     pthread_mutex_t mutex_planificador = PTHREAD_MUTEX_INITIALIZER;
                        pthread_cond_t comenzar_planificador = PTHREAD_COND_INITIALIZER; */
    pthread_mutex_lock(&mutex_planificador);
    pthread_cond_signal(&comenzar_planificador);
    pthread_mutex_unlock(&mutex_planificador);

    readline("> "); // Readline para que no se termine el programa
    return 0;
}
