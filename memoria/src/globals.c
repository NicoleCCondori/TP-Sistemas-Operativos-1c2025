#include"../include/globals.h"

t_config *config;
t_log *logger;
t_list *process_list;

void init_globals(){
    config = levantar_config(getcwd(NULL,0), "memoria");
    logger = levantar_log(getcwd(NULL,0), "memoria", config_get_string_value(config,"LOG_LEVEL"));
    process_list = list_create();
}