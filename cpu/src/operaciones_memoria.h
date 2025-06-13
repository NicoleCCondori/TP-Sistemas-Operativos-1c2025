#ifndef OPERACIONES_MEMORIA_H_
#define OPERACIONES_MEMORIA_H_

#include "cpu_utils.h"

char *fetch(int fd_, int pid, uint32_t *pc);
void update_context(int fd_, uint32_t PID, uint32_t PC);

t_TLB *buscar_en_TLB(uint32_t pid, uint32_t nro_pagina);
void agregar_a_tlb(uint32_t pid, uint32_t nro_pagina, uint32_t marco);
void algoritmo_de_sustitucion(uint32_t pid, uint32_t nro_pagina, uint32_t marco);
uint32_t mmu(uint32_t PID, uint32_t dir_logica);

#endif