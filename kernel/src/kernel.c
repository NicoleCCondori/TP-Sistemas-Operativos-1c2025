#include <kernel.h>



int main(int argc, char* argv[]) {
    //descomentar para entrega

    //if (argc!=3){
    //    fprintf(stderr, "Error: faltan argumentos.");
    //    return EXIT_FAILURE;
    //}

    char* path = "/home/utnso/Desktop/tp-2025-1c-Ya-fue-compila/kernel/test.txt";
    int size = 256;

    t_PCB *primer_proceso = malloc(sizeof(t_PCB));
    primer_proceso->file_path = path;
    primer_proceso->size = size;
    primer_proceso->PID = 0;

    // CARGARLO EN LA COLA DE NEW!!!!!

    // Arrancar los planificadores
    planificar();

    //CARGO INFO DEL .CONFIG, LOG Y VARIABLES
    iniciar_kernel();

    // INICIAR PROCESO 0 ---> LO VA A HACER NAHUEL

    // INICIALIZAR HILOS PARA QUE SE CONECTEN TODOS
    iniciar_servidores_kernel();

    readline("> "); // SE QUEDA ESPERANDO UN ENTER
    // SEMÁFORO PARA QUE ARRANQUE EL PLANIFICADOR DE LARGO PLAZO
    return 0;
}
