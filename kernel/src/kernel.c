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
    sem_post(&signal_new);
    
    // Arrancar los planificadores
    planificar();

    // CARGO INFO DEL .CONFIG, LOG Y VARIABLES

    // INICIAR PROCESO 0 ---> LO VA A HACER NAHUEL

    // INICIALIZAR HILOS PARA QUE SE CONECTEN TODOS
    iniciar_servidores_kernel();
    readline("> "); // SE QUEDA ESPERANDO UN ENTER
    pthread_mutex_t mutex_planificador = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t comenzar_planificador = PTHREAD_COND_INITIALIZER;
    pthread_mutex_lock(&mutex_planificador);
    pthread_cond_signal(&comenzar_planificador);
    pthread_mutex_unlock(&mutex_planificador);

    readline("> "); // Readline para que no se termine el programa
    return 0;
}
