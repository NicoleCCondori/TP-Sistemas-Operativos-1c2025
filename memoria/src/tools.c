#include "../include/tools.h"

t_PCB process_initiate(int PID, int size, char *file_path)
{
    t_PCB pcb = malloc(sizeof(*pcb));
    pcb->PID = PID;
    pcb->size = size;
    pcb->instructions = list_create();
    load_list_instructions(pcb->instructions, file_path);
    return pcb;
}

void retardo_respuesta()
{
    usleep((useconds_t)config_get_int_value(config, "RETARDO_MEMORIA") * 1000);
}

void retardo_swap()
{
    usleep((useconds_t)config_get_int_value(config, "RETARDO_SWAP") * 1000);
}

void load_list_instructions(t_list *list_instructions, const char *path)
{
    const int MAX_LINE_LENGTH = 256;
    FILE *pseudocodigo;
    char buffer[MAX_LINE_LENGTH];

    pseudocodigo = fopen(path, "r");

    if (pseudocodigo == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo.\n");
        abort();
    }

    while (fgets(buffer, MAX_LINE_LENGTH, pseudocodigo) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *buffer_add = malloc(sizeof(buffer));
        strcpy(buffer_add, buffer);
        list_add(list_instructions, buffer_add);
    }

    fclose(pseudocodigo);
}