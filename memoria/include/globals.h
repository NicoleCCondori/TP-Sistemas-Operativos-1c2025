#ifndef UTILS_GLOBALS_H_
#define UTILS_GLOBALS_H_

#include "utils/hello.h"    // utilidades compartidas
#include <commons/config.h> // commons
#include <commons/log.h>
#include "utils/protocolo.h"
#include "utils/server.h"
#include "kernel_tasks.h"
#include "cpu_tasks.h"
#include "tools.h"

extern t_log *logger;
extern t_config *config;

void init_globals();

#endif