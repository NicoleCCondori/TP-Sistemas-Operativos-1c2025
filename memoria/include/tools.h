#ifndef UTILS_TOOLS_H_
#define UTILS_TOOLS_H_

#include"globals.h"

t_PCB process_initiate(int PID, int size, char* path);
void retardo_respuesta();
void retardo_swap();
void load_list_instructions(t_list *list_instructions, const char *path);

#endif