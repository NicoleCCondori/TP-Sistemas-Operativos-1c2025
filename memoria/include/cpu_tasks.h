#ifndef UTILS_CPUTASKS_H_
#define UTILS_CPUTASKS_H_

#include "globals.h"

void atenderCpu(void *);
void execution_context(int);
void get_instruction(int);
void update_context(int);
void get_entradas_nivel(int);
void write_mem(int);
void read_mem(int);
void pedir_pagina_completa(int);
void escribir_pagina_completa(int);            



#endif