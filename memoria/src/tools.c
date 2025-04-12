#include "../include/tools.h"

t_PCB process_initiate(int PID, int size)
{
    t_PCB pcb = malloc(sizeof(*pcb));
    pcb->PID = PID;
    pcb->size = size;

    return pcb;
}

void retardo_respuesta(){
    usleep((useconds_t)config_get_int_value(config,"RETARDO_RESPUESTA") * 1000);
}