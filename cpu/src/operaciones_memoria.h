#ifndef OPERACIONES_MEMORIA_H_
#define OPERACIONES_MEMORIA_H_

#include "cpu_utils.h"

char *fetch(int fd_, int pid, uint32_t *pc);
void update_context(int fd_, uint32_t PID, uint32_t PC);

#endif