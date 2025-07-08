#ifndef TABLAS_PAGINAS_H
#define TABLAS_PAGINAS_H

#include "globals.h"

tabla_nivel_t* crear_tabla_recursiva(int nivel_actual, int* paginas_restantes, int* nro_pagina_base);
bool crear_tablas_para_proceso(t_PCB* pcb);
void iniciar_memoria_usuario();

int contar_marcos_libres();
int obtener_marco_libre();
void asignar_marcos_a_paginas(t_PCB* pcb, tabla_nivel_t* tabla);
void liberar_marcos_memoria(tabla_nivel_t* tabla);
void liberar_tabla_recursiva(tabla_nivel_t* tabla);
int obtener_marco_desde_tabla(t_PCB* pcb, tabla_nivel_t* tabla_raiz, uint32_t* entradas_nivel);
void copiar_paginas_a_buffer(t_PCB* pcb, tabla_nivel_t* tabla, char* buffer, size_t* offset);
#endif