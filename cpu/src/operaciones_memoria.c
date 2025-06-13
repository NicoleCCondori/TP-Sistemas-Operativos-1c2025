#include "operaciones_memoria.h"

void get_context(uint32_t PID, uint32_t *PC, int socket_connection)
{
    t_paquete *paquete_send = crear_paquete(OP_GET_EXECUTION_CONTEXT);
    t_buffer *buffer = buffer_create(SIZEOF_UINT32);
    buffer_add_uint32(buffer, PID);
    buffer->offset = 0;
    paquete_send->buffer = buffer;

    enviar_paquete(paquete_send, socket_connection);
    eliminar_paquete(paquete_send);
/*     uint8_t inst = OP_GET_EXECUTION_CONTEXT;
    send(socket_connection, &inst, SIZEOF_UINT8,0);
    uint8_t pid = PID;
    send(socket_connection, &pid, SIZEOF_UINT8,0); */
    // Se recibe el contexto de ejecución.
    recv(socket_connection, PC, SIZEOF_UINT32, 0);
}

char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC)
{
    // Enviar a memoria
    //  Serializar PID y PC
    t_paquete *paquete_send_inst = crear_paquete(OP_GET_INSTRUCTION);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    enviar_paquete(paquete_send_inst, socket_cliente);
    eliminar_paquete(paquete_send_inst);

    // esperar los datos de memoria
    t_buffer *buffer_r;
    buffer_r = malloc(sizeof(t_buffer));
    buffer_recv(socket_cliente, buffer_r);
    // Se recibe el contexto de ejecución.
    uint32_t str_size;
    char *inst = buffer_read_string(buffer_r, &str_size);

    buffer_destroy(buffer_r);
    return inst;
}

char *fetch(int fd_, int PID, uint32_t *PC)
{
    get_context(PID, PC, fd_);
    log_info(cpu_logger, "## PID: <%d> - FETCH - Program Counter: <%d>", PID, *PC);
    return recv_instruction(fd_, PID, *PC);
}

void update_context(int fd_, uint32_t PID, uint32_t PC){
    t_paquete *paquete_send_inst = crear_paquete(OP_UPDATE_CONTEXT);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    enviar_paquete(paquete_send_inst, fd_);
    eliminar_paquete(paquete_send_inst);
}

t_TLB *buscar_en_TLB(uint32_t pid, uint32_t nro_pagina)
{
    bool tlb_is_in(void *ptr)
    {
        t_TLB *aux_tlb = (t_TLB *)ptr;
        return (aux_tlb->pid == pid && aux_tlb->pagina == nro_pagina);
    }
    return list_find(tlb_list, tlb_is_in);
}

void agregar_a_tlb(uint32_t pid, uint32_t nro_pagina, uint32_t marco)
{
    t_TLB *nuevo = malloc(sizeof(t_TLB));
    if(nuevo == NULL)
    {
        log_info(cpu_logger, "Error para asignar memoria a la nueva entrada en la tlb\n");
        return;
    }
    nuevo->pid = pid;
    nuevo->pagina = nro_pagina;
    nuevo->marco = marco;
    list_add(tlb_list, nuevo);
    log_info(cpu_logger, "Se agregó una nueva entrada en la tlb\n");
}

void algoritmo_de_sustitucion(uint32_t pid, uint32_t nro_pagina, uint32_t marco)
{
    switch(algoritmo_sustitucion)
    {
        case FIFO:
            list_remove_and_destroy_element(tlb_list, 0, free);
            agregar_a_tlb(pid, nro_pagina, marco);
            break;
        case LRU:
            t_TLB* entrada_menos_usada = NULL;
            for (int i = 0; i < list_size(tlb_list); i++)
            {
                t_TLB* entrada_actual = list_get(tlb_list, i);
                if (entrada_menos_usada == NULL || entrada_actual->contadorLRU < entrada_menos_usada->contadorLRU)
                {
                    entrada_menos_usada = entrada_actual;
                }
            }

            if (entrada_menos_usada != NULL)
            { 
                // Ahra si reemplazo
                entrada_menos_usada->pid = pid;
                entrada_menos_usada->pagina = nro_pagina;
                entrada_menos_usada->marco = marco;
                entrada_menos_usada->contadorLRU = LRU_counter++;
            }
            break;
        default:
            log_error(cpu_logger, "Error con el algoritmo de sustitución\n");
            abort();
            break;
    }
}

uint32_t mmu(uint32_t PID, uint32_t dir_logica)
{
    uint32_t dir_fisica = 0;

    uint32_t nro_pagina = floor(dir_logica / tamanio_pagina);
    uint32_t desplazamiento = dir_logica % tamanio_pagina;
    
    uint32_t entradas_nivel[cant_niveles];
    for(uint32_t nivel = 0; nivel < cant_niveles; nivel++)
    {
        entradas_nivel[nivel] = (nro_pagina / (uint32_t)pow(cant_entradas_tabla, (cant_niveles - nivel - 1))) % cant_entradas_tabla;
    }

    t_TLB *retorno_tlb = buscar_en_TLB(PID, nro_pagina);
    if(retorno_tlb != NULL)
    {
        log_info(cpu_logger, "PID: <%d> - TLB HIT - Pagina: <%d>", PID, nro_pagina);
        retorno_tlb->contadorLRU = LRU_counter++;
        dir_fisica = retorno_tlb->marco * tamanio_pagina + desplazamiento;
    } else{
        log_info(cpu_logger, "PID: <%d> - TLB MISS - Pagina: <%d>", PID, nro_pagina);
        
        //enviarlo a memoria para obtener el marco
        t_paquete *paq_send = crear_paquete(OP_MARCO);
        t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * (cant_niveles + 1));
        buffer_add_uint32(buffer_send, (uint32_t)PID);
        for(uint32_t nivel = 0; nivel < cant_niveles; nivel++)
        {
            buffer_add_uint32(buffer_send, entradas_nivel[nivel]);
        }
        buffer_send->offset = 0;

        paq_send->buffer = buffer_send;
        enviar_paquete(paq_send, fd_memoria);
        eliminar_paquete(paq_send);

        uint32_t marco_de_memoria;
        recv(fd_memoria, &marco_de_memoria, SIZEOF_UINT32, 0);
        log_info(cpu_logger, "PID: <%d> - OBTENER MARCO - Página: <%d> - Marco: <%d>", PID, nro_pagina, marco_de_memoria);

        //si aún la tlb no esta llena -> Se lo agrega a la tlb
        if(list_size(tlb_list) < ENTRADAS_TLB)
        {
            agregar_a_tlb(PID, nro_pagina, marco_de_memoria);
        } else{
            algoritmo_de_sustitucion(PID, nro_pagina, marco_de_memoria);
        }
        dir_fisica = marco_de_memoria * tamanio_pagina + desplazamiento;
    }
    return dir_fisica;
}