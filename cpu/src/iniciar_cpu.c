#include "iniciar_cpu.h"


void iniciar_cpu(){
    iniciar_logger();
    iniciar_configs();
    mostrar_configs();
}


void iniciar_logger(){
    cpu_logger = log_create("cliente.log", "LOGGER_CPU", true, LOG_LEVEL_INFO);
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