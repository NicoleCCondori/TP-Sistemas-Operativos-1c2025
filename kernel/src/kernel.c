#include <kernel.h>



int main(int argc, char* argv[]) {
    //descomentar para entrega

    //if (argc!=3){
    //    fprintf(stderr, "Error: faltan argumentos.");
    //    return EXIT_FAILURE;
    //}



    //CARGO INFO DEL .CONFIG
    iniciar_kernel();


    //crear listas(se poodria meter todo en una funcion, incluso dentro de iniciar_kernel)
    dispositivos_ios_conectados = list_create();    //inicializo lista de ios




    printf("Ingrese cantidad de dispositivos de entrada-salida a conectar:");
    scanf("%d", &cant_io);
    printf("Ingrese la cantidad de CPUs disponibles:");
    scanf("%d", &cant_cpu);
    printf("Se conectarán %d dispositivos de E/S y hay %d CPUs disponibles.\n", cant_io, cant_cpu);

    
    conexiones_io();

    //conexiones_cpu_dispatch;
    //conexiones_cpu_interrupt;

    
    while(1){
        sleep(2);
    }

    //los join deberian ir al finalizar todas los procesos o instrucciones



    //t_log *log;
    //int fd_memoria = crear_conexion("r","p");
    
    //send_handshake(log,fd_memoria,"KERNEL/MEMORIA",KERNEL);
    return 0;
}
