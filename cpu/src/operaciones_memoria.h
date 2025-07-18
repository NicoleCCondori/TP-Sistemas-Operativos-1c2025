#ifndef OPERACIONES_MEMORIA_H_
#define OPERACIONES_MEMORIA_H_

#include "cpu_utils.h"
#include "iniciar_cpu.h"

char *fetch(int fd_, int pid, uint32_t pc);
void update_context(int fd_, uint32_t PID, uint32_t PC);

t_TLB *buscar_en_TLB(uint32_t pid, uint32_t nro_pagina);
void agregar_a_tlb(uint32_t pid, uint32_t nro_pagina, uint32_t marco);
void algoritmo_de_sustitucion(uint32_t pid, uint32_t nro_pagina, uint32_t marco);
uint32_t mmu(uint32_t PID, uint32_t dir_logica);

t_CACHE_PAG *encontrar_victima_cache();
t_CACHE_PAG* buscar_en_cache(uint32_t pid, uint32_t nro_pagina);
void actualizar_uso_cache(t_CACHE_PAG* entrada);
void desalojar_pagina_cache(t_CACHE_PAG* entrada);
void free_cache_entrada(t_CACHE_PAG* entrada);
void agregar_o_reemplazar_en_cache(uint32_t pid, uint32_t nro_pagina, uint32_t marco, char* contenido_pagina);
void limpiar_cache();
void limpieza_de_tlb_y_cache();
void limpiar_tlb_y_cache(uint32_t pid);
void limpiar_tlb_por_pid(uint32_t pid);
void limpiar_cache_por_pid(uint32_t pid);

#endif