#include <kernel.h>


int main(int argc, char* argv[]) {
    //descomentar para entrega

    //if (argc!=3){
    //    fprintf(stderr, "Error: faltan argumentos.");
    //    return EXIT_FAILURE;
    //}


    //CARGO INFO DEL .CONFIG
    iniciar_kernel();

    

    //creo tres hilos para estar atento a las conexiones de io y cpu

    pthread_t hilo_io_t; //, hilo_dispatch_t, hilo_interrupt_t;

    pthread_create(&hilo_io_t, NULL, conexiones_io, NULL);

    //pthread_create(&hilo_dispatch_t, NULL, conexiones_cpu_dispatch, NULL);
    //pthread_create(&hilo_interrupt_t, NULL, conexiones_cpu_interrupt, NULL);

    
    while(1){
        sleep(2);
    }

    //los join deberian ir al finalizar todas los procesos o instrucciones
    pthread_join(hilo_io_t, NULL);
    //pthread_join(hilo_dispatch_t, NULL);
    //pthread_join(hilo_interrupt_t, NULL);


    //t_log *log;
    //int fd_memoria = crear_conexion("r","p");
    
    //send_handshake(log,fd_memoria,"KERNEL/MEMORIA",KERNEL);
    return 0;
}
