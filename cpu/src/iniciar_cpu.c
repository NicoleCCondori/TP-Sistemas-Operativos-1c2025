#include "iniciar_cpu.h"


void iniciar_cpu(uint32_t id){
    iniciar_logger(id);
    iniciar_configs();
    mostrar_configs();
    //dict_protocol();
}

void iniciar_logger(uint32_t id){
    char arch_cpu_con_id[64];
    sprintf(arch_cpu_con_id, "cpu_%d.log", id);
    cpu_logger = log_create(arch_cpu_con_id, "LOGGER_CPU", true, LOG_LEVEL_INFO);
	if( cpu_logger == NULL){
		perror ("Algo raro paso con el log, nose pudo crear o encontrar el archivo");
		exit(EXIT_FAILURE);
	}
}

void iniciar_configs(){
    cpu_config = config_create("/home/utnso/tp-2025-1c-Ya-fue-compila/cpu/cpu.config");
    
    if (cpu_config == NULL) {
        // No se pudo crear el config, terminemos el programa
		perror("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);
        }	
    
    IP_MEMORIA=config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA=config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_KERNEL=config_get_string_value(cpu_config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH=config_get_string_value(cpu_config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT=config_get_string_value(cpu_config, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB=config_get_int_value(cpu_config, "ENTRADAS_TLB");
    REEMPLAZO_TLB=config_get_string_value(cpu_config, "REEMPLAZO_TLB");
    ENTRADAS_CACHE=config_get_int_value(cpu_config, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE=config_get_string_value(cpu_config, "REEMPLAZO_CACHE");
    RETARDO_CACHE=config_get_int_value(cpu_config, "RETARDO_CACHE");
    LOG_LEVEL=config_get_string_value(cpu_config, "LOG_LEVEL");
}

void mostrar_configs(){

    log_info(cpu_logger, "IP_MEMORIA: %s", IP_MEMORIA);
    log_info(cpu_logger, "PUERTO_MEMORIA: %s", PUERTO_MEMORIA);
    log_info(cpu_logger, "IP_KERNEL: %s", IP_KERNEL);
    log_info(cpu_logger, "PUERTO_KERNEL_DISPATCH: %s", PUERTO_KERNEL_DISPATCH);
    log_info(cpu_logger, "PUERTO_KERNEL_INTERRUPT: %s",PUERTO_KERNEL_INTERRUPT);
    log_info(cpu_logger, "ENTRADAS_TLB: %i",ENTRADAS_TLB);
    log_info(cpu_logger, "REEMPLAZO_TLB: %s",REEMPLAZO_TLB);
    log_info(cpu_logger, "ENTRADAS_CACHE: %i",ENTRADAS_CACHE);
    log_info(cpu_logger, "REEMPLAZO_CACHE: %s",REEMPLAZO_CACHE);
    log_info(cpu_logger, "RETARDO_CACHE: %i",RETARDO_CACHE);
    log_info(cpu_logger, "LOG_LEVEL: %s",LOG_LEVEL);
}

void conectar_kernel_dispatch(uint32_t id){
    //Cliente CPU a kernel_dispatch
    log_info(cpu_logger,"Intento de conexion con kernel_dispatch...");
    
    fd_kernel_dispatch = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    send_handshake(cpu_logger, fd_kernel_dispatch,"CPU -> KERNEL_DISPATCH", CPU);
    
    /*uint8_t cpu_id = (uint8_t)id;
    send(fd_kernel_dispatch, &cpu_id, SIZEOF_UINT8, 0);
    uint8_t response;
    recv(fd_kernel_dispatch, &response, SIZEOF_UINT8, MSG_WAITALL);

    if(response == -1){
        log_error(cpu_logger, "No se pudo conectar al kernel");
        abort();
    }*/
    log_info(cpu_logger, "Voy a enviar el id a kernel_dispatch...");
    /*t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete); // Inicializa el buffer interno
    buffer_add_uint32(paquete->buffer, id);

    send(fd_kernel_dispatch, &(paquete->buffer->size), sizeof(uint32_t), 0);
    send(fd_kernel_dispatch, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);*/
    
    //hilo para conectarse con Kernel Dispatch / atender
    pthread_t hilo_kernel_dispatch;  
    pthread_create(&hilo_kernel_dispatch, NULL, (void*)cpu_escucha_kernel_dispatch, &fd_kernel_dispatch);
    pthread_detach(hilo_kernel_dispatch);  
}

void conectar_kernel_interrupt(uint32_t id){
    //Cliente CPU a kernel_interrupt
    log_info(cpu_logger,"Intento de conexion con kernel_interrupt...");
    fd_kernel_interrupt = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    send_handshake(cpu_logger, fd_kernel_interrupt,"CPU -> KERNEL_INTERRUPT", CPU);
    
    log_info(cpu_logger, "Voy a enviar el id a kernel_Interrupt...");
    /*t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete); // Inicializa el buffer interno
    buffer_add_uint32(paquete->buffer, id);

    send(fd_kernel_interrupt, &(paquete->buffer->size), sizeof(uint32_t), 0);
    send(fd_kernel_interrupt, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);
*/
    //hilo para conectarse con Kernel Interrupt / atender
    pthread_t hilo_kernel_interrupt;
    pthread_create(&hilo_kernel_interrupt, NULL, (void*)cpu_escucha_kernel_interrupt,NULL);
    pthread_detach(hilo_kernel_interrupt);
}

void conectar_memoria(){
    //Cliente CPU a memoria
    log_info(cpu_logger,"Intento de conexion con memoria...");
    fd_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    send_handshake(cpu_logger, fd_memoria,"CPU -> MEMORIA", CPU);

    //hilo para conectarse con Memoria / atender
    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, (void*)cpu_escucha_memoria,NULL);
    pthread_detach(hilo_memoria);
}

/*void dict_protocol()
{
    t_dictionary *dict = dictionary_create();

    // Peticiones de ejecución
    dictionary_put(dict, "OP_NOOP", OP_NOOP);
    dictionary_put(dict, "OP_GOTO", OP_GOTO);
    dictionary_put(dict, "OP_WRITE_MEM", OP_WRITE_MEM);
    dictionary_put(dict, "OP_READ_MEM", OP_READ_MEM);
    dictionary_put(dict, "OP_IO", OP_IO);
    dictionary_put(dict, "OP_DUMP_MEMORY", OP_DUMP_MEMORY);
    dictionary_put(dict, "OP_EXIT", OP_EXIT);
    dictionary_put(dict, "OP_INIT_PROC",OP_INIT_PROC );
}*/
