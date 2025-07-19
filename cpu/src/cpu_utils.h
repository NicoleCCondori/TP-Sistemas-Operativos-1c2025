#ifndef CPU_UTILS_H_
#define CPU_UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <utils/hello.h>     //por makefile se buscan .h a partir de /src
#include "utils/protocolo.h"
#include "utils/server.h"
#include <readline/readline.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <pthread.h>
#include "iniciar_cpu.h"

extern int memoria_fd;
extern int fd_kernel_interrupt;


#endif