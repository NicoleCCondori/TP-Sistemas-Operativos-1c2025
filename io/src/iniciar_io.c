#include "iniciar_io.h"

void iniciar_io(char *nombre_config)
{
    iniciar_logger();
    iniciar_configs(nombre_config);
    mostrar_configs();
}

void iniciar_logger()
{
    io_logger = log_create("cliente.log", "LOGGER_IO", true, LOG_LEVEL_INFO);
    if (io_logger == NULL)
    {
        perror("Error Log: No se pudo crear o encontrar el archivo.");
        exit(EXIT_FAILURE);
    }
}

void iniciar_configs(char *nombre_config)
{
    char *cwd = getcwd(NULL, 0);
    io_config = levantar_config(cwd, nombre_config);
    free(cwd);
    IP_KERNEL = config_get_string_value(io_config, "IP_KERNEL");
    PUERTO_KERNEL = config_get_string_value(io_config, "PUERTO_KERNEL");
    LOG_LEVEL = config_get_string_value(io_config, "LOG_LEVEL");
}

void mostrar_configs()
{
    log_info(io_logger, "IP_KERNEL: %s", IP_KERNEL);
    log_info(io_logger, "PUERTO_KERNEL: %s", PUERTO_KERNEL);
    log_info(io_logger, "LOG_LEVEL: %s", LOG_LEVEL);
}