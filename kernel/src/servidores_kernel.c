#include "servidores_kernel.h"

void conexiones_io(){
<<<<<<< HEAD
    fd_kernel_io = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_IO);
=======
    fd_kernel_io = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_IO);
>>>>>>> main
    log_info(kernel_logger, "Esperando conexion de IOs...");
    
    for (int i = 0; i < cant_io; i++){
        fd_io = esperar_cliente(kernel_logger, fd_kernel_io);
        
        char* nombre_io = recibir_mensaje_string(fd_io);
        log_info(kernel_logger, "Se conectó IO: %s", nombre_io);

        dispositivo_io_t* nueva_io = malloc(sizeof(dispositivo_io_t));
        nueva_io->nombre = nombre_io;
        nueva_io->socket_fd = fd_io;
        nueva_io->cola_bloqueados = queue_create();
        nueva_io->esta_libre = true;

        list_add(dispositivos_ios_conectados, nueva_io);
    }

    log_info(kernel_logger, "Se conectaron todas las IOs esperadas.");
        
}





//void conexiones_cpu_dispatch();
//void conexiones_cpu_interrupt();
