#include <kernel.h>

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "Uso: %s <archivo_pseudocodigo> <tamanio_proceso> <archivo_config>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char* nombre_archivo_pseudocodigo = argv[1];
    int tamanio_proceso = atoi(argv[2]);
    char* nombre_config = argv[3];

    // Armar ruta del pseudocódigo
    //char *ruta_pseudocodigo = armar_ruta_pseudocodigo(nombre_archivo_pseudocodigo);

    iniciar_kernel(nombre_config);

    //char *path = "/home/utnso/Desktop/tp-2025-1c-Ya-fue-compila/kernel/test.txt";
    //int size = 256;
    t_PCB *new_pcb = init_process(nombre_archivo_pseudocodigo, tamanio_proceso);
    
    list_add(new_list, new_pcb);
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


