#include "io.h"

int main(int argc, char* argv[]) {
    //para las pruebas en vscode/launch.json limpiar args[]
    if (argc!=2){
        fprintf(stderr, "Error falta el nombre del dispositivo IO.");
        return EXIT_FAILURE;
    }

    //guardo el nombre recibido
    nombre_io = argv[1];

    //CARGO INFO DEL .CONFIG
    iniciar_io();
    



    conexion_io_kernel();


    //dejo este while para que no termine de ejecutar: a futuro io permanece conextado\
    //esperando instrucciones de kernel(basicamente sera dormir procesos)
    while (1) {
        sleep(1); 
    }

    //saludar("io");
    return 0;
}
