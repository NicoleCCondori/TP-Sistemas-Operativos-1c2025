#include "../include/tools.h"

t_PCB *process_initiate(int PID, int size, char *file_name)
{
    t_PCB *pcb = malloc(sizeof(*pcb));
    pcb->PID = PID;
    pcb->size = size;
    pcb->instructions = list_create();
    load_list_instructions(pcb->instructions, file_name);

    // Inicializar todos los campos de métricas a cero
    pcb->acceso_tabla = 0;
    pcb->instrucciones_solicitadas = 0;
    pcb->bajadas_swap = 0;
    pcb->subidas_memoria = 0;
    pcb->lecturas = 0;
    pcb->escrituras = 0;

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

void load_list_instructions(t_list *list_instructions, const char *name)
{
    const int MAX_LINE_LENGTH = 256;
    FILE *pseudocodigo;
    char buffer[MAX_LINE_LENGTH];
    char *path_base = config_get_string_value(config, "PATH_INSTRUCCIONES");
    char *full_path = strdup(path_base);
    string_append(&full_path, name);
    pseudocodigo = fopen(full_path, "r");

    if (pseudocodigo == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo.\n");
        abort();
    }

    while (fgets(buffer, MAX_LINE_LENGTH, pseudocodigo) != NULL)
    {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *buffer_add = malloc(strlen(buffer) + 1);
        strcpy(buffer_add, buffer);
        list_add(list_instructions, buffer_add);
    }
    free(full_path);
    fclose(pseudocodigo);
}

void safe_pcb_add(t_list *list, t_PCB *pcb, pthread_mutex_t *mutex)
{
    pthread_mutex_lock(mutex);
    list_add(list, pcb);
    log_debug(logger, "Proceso agregado a la lista de procesos de memoria");
    pthread_mutex_unlock(mutex);
}

t_PCB *safe_pcb_get(int pid)
{
    pthread_mutex_lock(&mutex_process_list);
    t_PCB *pcb_to_get;
    pcb_to_get = get_PCB(pid);
    pthread_mutex_unlock(&mutex_process_list);

    return pcb_to_get;
}

t_PCB *safe_pcb_remove(t_list *list, int pid, pthread_mutex_t *mutex)
{
    t_PCB *pcb_to_remove;
    pthread_mutex_lock(mutex);
    pcb_to_remove = get_PCB(pid);
    list_remove_element(process_list, pcb_to_remove);
    log_debug(logger, "Proceso eliminado de la lista de procesos de memoria");
    pthread_mutex_unlock(mutex);

    return pcb_to_remove;
}

t_PCB *get_PCB(int PID)
{
    bool pcb_is_in(void *ptr)
    {
        t_PCB *aux_pcb = (t_PCB *)ptr;
        return (aux_pcb->PID == PID);
    }

    t_PCB *aux_pcb = list_find(process_list, pcb_is_in);

    return aux_pcb;
}

void free_instructions(void *ptr)
{
    // t_PCB *pcb_aux = (t_PCB *)ptr;
    // free(pcb_aux->instructions);
    free(ptr);
}