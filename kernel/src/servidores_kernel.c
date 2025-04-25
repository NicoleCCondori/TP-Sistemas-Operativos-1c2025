#include "servidores_kernel.h"

void iniciar_servidores_kernel()
{
    pthread_t cpu_dispatch;
    pthread_t cpu_interrupt;
    pthread_t io;

    pthread_create(&cpu_dispatch, NULL, recibir_conexiones_cpu_dispatch, NULL);
    pthread_create(&cpu_interrupt, NULL, recibir_conexiones_cpu_interrupt, NULL);
    pthread_create(&io, NULL, conexiones_io, NULL);

    pthread_detach(cpu_dispatch);
    pthread_detach(cpu_interrupt);
    pthread_detach(io);

    log_trace(kernel_logger, "Los tres servidores fueron montados...");
}

void *conexiones_io()
{

    fd_kernel_io = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_IO);
    log_info(kernel_logger, "Esperando conexion de IOs...");

    while (1)
    {
        fd_io = esperar_cliente(kernel_logger, fd_kernel_io);

        t_paquete *paquete = recibir_paquete(fd_io);

        if (paquete->op_code != HANDSHAKE) {
            log_error(kernel_logger, "Se esperaba HANDSHAKE y llegó otra cosa");
        continue;  //vuelve al inicio del while 
        }
        
        char *nombre_io = leer_string_del_buffer(paquete->buffer);
        int modulo = leer_int_del_buffer(paquete->buffer);
        if (modulo != IO_MODULO) {
            log_error(kernel_logger, "El módulo no corresponde a un IO.");
        continue;
        }   
        
        log_info(kernel_logger, "Se conectó IO: %s", nombre_io);

        dispositivo_io_t *nueva_io = malloc(sizeof(dispositivo_io_t));
        nueva_io->nombre = nombre_io;
        nueva_io->socket_fd = fd_io;
        nueva_io->cola_bloqueados = queue_create();
        nueva_io->esta_libre = true;
        pthread_mutex_init(&nueva_io->mutex, NULL); // este mutex es para acceder a la cola de este io

        int respuesta = 0; // 0 = handshake OK
        send(fd_io, &respuesta, sizeof(int), 0);

        pthread_mutex_lock(&mutex_lista_ios); // inicializar mutex
        list_add(dispositivos_ios_conectados, nueva_io);
        dictionary_put(io_dict, nueva_io->nombre, nueva_io);
        pthread_mutex_unlock(&mutex_lista_ios);

        eliminar_paquete(paquete);
    }
}

// void conexiones_cpu_dispatch();
// void conexiones_cpu_interrupt();

int connect_to_memory()
{
    // Creando conexión con memoria
    int socket_mem = crear_conexion(config_get_string_value(kernel_config, "IP_MEMORIA"), config_get_string_value(kernel_config, "PUERTO_MEMORIA"));
    log_debug(kernel_logger, "Conectado a memoria por FD: <%d>", socket_mem);
    if (send_handshake(kernel_logger, socket_mem, "KERNEL/MEMORIA", KERNEL))
    {
        return socket_mem;
    }
    else
    {
        log_error(kernel_logger, "Error al mandar el handshake en connect_to_memory");
        return -1;
    }
}