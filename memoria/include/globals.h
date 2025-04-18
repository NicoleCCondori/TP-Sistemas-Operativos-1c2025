#ifndef UTILS_GLOBALS_H_
#define UTILS_GLOBALS_H_

#include "utils/hello.h"    // utilidades compartidas
#include "utils/protocolo.h"
#include "utils/server.h"
#include <commons/config.h> // commons
#include <commons/log.h>
#include <commons/string.h>
#include "kernel_tasks.h"
#include "cpu_tasks.h"
#include "tools.h"
#include <semaphore.h>
#include <string.h>

extern t_log *logger;
extern t_config *config;
extern t_list *process_list;
extern pthread_mutex_t mutex_process_list;


void init_globals();

#endif