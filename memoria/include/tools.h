#ifndef UTILS_TOOLS_H_
#define UTILS_TOOLS_H_

#include "globals.h"

t_PCB *process_initiate(int PID, int size, char *path);
void retardo_respuesta();
void retardo_swap();
void load_list_instructions(t_list *list_instructions, const char *path);
void safe_pcb_add(t_list *list, t_PCB *pcb, pthread_mutex_t *mutex);
/**
 * @brief Elimina un pcb de la lista y lo libera.
 * @param lista La lista donde se encuentra el pcb.
 * @param pid pid del pcb.
 * @param mutex dirección del mutex de la lista.
 */
t_PCB *safe_pcb_remove(t_list *list, int pid, pthread_mutex_t *mutex);
t_PCB *safe_pcb_get(int pid);
/**
 * @brief Devuelve un pcb de la lista de procesos, no usa mutex, así que cuidado.
 * @param PID pid del pcb.
 */
t_PCB *get_PCB(int PID);
void free_instructions(void* ptr);

#endif