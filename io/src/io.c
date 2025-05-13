#include "io.h"

int main(int argc, char* argv[]) {
    //para las pruebas en vscode/launch.json limpiar args[]
    /* if (argc!=2){
        fprintf(stderr, "Error falta el nombre del dispositivo IO.");
        return EXIT_FAILURE;
    } */

    //guardo el nombre recibido
    nombre_io = "TECLADO";
    //nombre_io = obtener_nombre_io(argv[1]);

    printf("Nombre IO recibido: %s\n", nombre_io);

    //CARGO INFO DEL .CONFIG
    iniciar_io();
    
    conexion_io_kernel();

    antender_kernel();

    //dejo este while para que no termine de ejecutar: a futuro io permanece conextado\
    //esperando instrucciones de kernel(basicamente sera dormir procesos)

    //saludar("io");

    free(nombre_io); 
    return 0;
}






char* obtener_nombre_io(char* argumento) {
    char* nombre = malloc(strlen(argumento) + 1);
    if (nombre == NULL) {
        perror("malloc");
        exit(1);
    }
    strcpy(nombre, argumento);
    return nombre;
}
