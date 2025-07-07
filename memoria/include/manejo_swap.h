#ifndef MANEJO_SWAP_H
#define MANEJO_SWAP_H

#include "globals.h"

#define FACTOR_SWAP 10 // tomamos un valor base mayor al de ram(en algun punto contemplar la posibilidad de que se llene)

void mover_proceso_a_swap(t_PCB*);
void liberar_marcos_swap(tabla_nivel_t*);
void suspender_tabla(tabla_nivel_t* , t_PCB* );
void desuspender_tabla(tabla_nivel_t*, t_PCB*);
void liberar_marcos_swap(tabla_nivel_t*);
void limpiar_marco_en_swap(int);
#endif