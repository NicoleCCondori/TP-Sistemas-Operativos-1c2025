#include "iniciar_io.h"

void iniciar_io(){
    iniciar_logger();
    iniciar_configs();
    mostrar_configs();
}

void iniciar_logger(){
    io_logger = log_create("cliente.log", "LOGGER_IO", true, LOG_LEVEL_INFO);
    if(io_logger == NULL){
        perror("Error Log: No se pudo crear o encontrar el archivo.");
        exit(EXIT_FAILURE);
    }
}

void iniciar_configs(){
    io_config = config_create("/home/utnso/tp-2025-1c-Ya-fue-compila/io/io.config");

    if (io_config == NULL) {
        // No se pudo crear el config, terminemos el programa
		perror("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);
    }

    IP_KERNEL = config_get_string_value(io_config, "PUERTO_ESCUCHA");
    PUERTO_KERNEL = config_get_string_value(io_config, "PUERTO_KERNEL");
    LOG_LEVEL = config_get_string_value(io_config, "LOG_LEVEL");
}


void mostrar_configs(){
    log_info(io_logger, "IP_KERNEL: %s", IP_KERNEL);
    log_info(io_logger, "PUERTO_KERNEL: %s", PUERTO_KERNEL);
    log_info(io_logger, "LOG_LEVEL: %s", LOG_LEVEL);
}