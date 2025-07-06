#ifndef UTILS_KERNELTASKS_H_
#define UTILS_KERNELTASKS_H_

#include "globals.h"

void *atenderKernel(void *);
void process_create(int);
/**
 * @brief Finaliza el proceso, pero le falta correcta implementación de memoria.
 * 
 */
void finalizar_proceso(int);
void liberar_tabla_recursiva(tabla_nivel_t* tabla);


#endif