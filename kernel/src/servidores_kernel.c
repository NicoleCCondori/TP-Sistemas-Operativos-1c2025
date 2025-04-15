#include "servidores_kernel.h"

void conexiones_io(){
    //fd_kernel_io = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    log_info(kernel_logger, "Esperando conexion de IOs...");
    
    while(1){
        fd_io = esperar_cliente(kernel_logger, fd_kernel_io);
        



    }
}




//void conexiones_cpu_dispatch();
//void conexiones_cpu_interrupt();
