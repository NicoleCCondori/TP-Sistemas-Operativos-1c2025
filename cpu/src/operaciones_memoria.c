#include "operaciones_memoria.h"

void get_context(uint32_t PID, uint32_t *PC, int socket_connection)
{
    t_paquete *paquete_send = crear_paquete(OP_GET_EXECUTION_CONTEXT);
    free(paquete_send->buffer);
    t_buffer *buffer = buffer_create(SIZEOF_UINT32);
    buffer_add_uint32(buffer, PID);
    buffer->offset = 0;
    paquete_send->buffer = buffer;
    send(memoria_fd, &(paquete_send->op_code), sizeof(uint8_t), 0);
    send(memoria_fd, &(paquete_send->buffer->size), sizeof(uint32_t), 0);
    send(memoria_fd, paquete_send->buffer->stream, paquete_send->buffer->size, 0);
    //enviar_paquete(paquete_send, socket_connection);
    eliminar_paquete(paquete_send);
/*     uint8_t inst = OP_GET_EXECUTION_CONTEXT;
    send(socket_connection, &inst, SIZEOF_UINT8,0);
    uint8_t pid = PID;
    send(socket_connection, &pid, SIZEOF_UINT8,0); */
    // Se recibe el contexto de ejecución.
    recv(socket_connection, PC, SIZEOF_UINT32, MSG_WAITALL);
}

char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC)
{
    // Enviar a memoria
    //  Serializar PID y PC

    t_paquete *paquete_send_inst = malloc(sizeof(t_paquete));
    paquete_send_inst->op_code = (uint8_t) OP_GET_INSTRUCTION;
    //free(paquete_send_inst->buffer);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    
    send(socket_cliente, &(paquete_send_inst->op_code), sizeof(uint8_t), 0);

    send(socket_cliente, &(paquete_send_inst->buffer->size), sizeof(uint32_t), 0);
    
    send(socket_cliente, paquete_send_inst->buffer->stream, paquete_send_inst->buffer->size, 0);
    
    //enviar_paquete(paquete_send_inst, socket_cliente);
    eliminar_paquete(paquete_send_inst);
    //eliminar_buffer(buffer_send_inst);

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

char *fetch(int fd_, int PID, uint32_t PC)
{
    //get_context(PID, PC, fd_);
    log_info(cpu_logger, "## PID: <%d> - FETCH - Program Counter: <%d>", PID, PC);
    return recv_instruction(fd_, PID, PC);
}

void update_context(int fd_, uint32_t PID, uint32_t PC){
    t_paquete *paquete_send_inst = crear_paquete(OP_UPDATE_CONTEXT);
    free(paquete_send_inst->buffer);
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
    nuevo->contadorLRU = LRU_counter++;
    list_add(tlb_list, nuevo);
    //log_info(cpu_logger, "Se agregó una nueva entrada en la tlb con pid: %d, nro pag:%d y marco: %d\n", pid,nro_pagina,marco);
}

void algoritmo_de_sustitucion(uint32_t pid, uint32_t nro_pagina, uint32_t marco)
{
    switch(algoritmo_sustitucion)
    {
        case FIFO:
            t_TLB* entrada_antigua = list_get(tlb_list, 0);
            if (entrada_antigua != NULL) {
                //log_info(cpu_logger, "FIFO - Saco la entrada: pid <%d>, pag <%d>, marco <%d>",entrada_antigua->pid, entrada_antigua->pagina, entrada_antigua->marco);
                log_info(cpu_logger, "Victima en FIFO Pag %d",entrada_antigua->pagina);
            }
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
                //log_info(cpu_logger, "LRU - Saco la entrada: pid <%d>, pag <%d>, marco <%d> - contadorLRU <%d>", entrada_menos_usada->pid, entrada_menos_usada->pagina, entrada_menos_usada->marco, entrada_menos_usada->contadorLRU);
                log_info(cpu_logger, "Victima en LRU Pag %d",entrada_menos_usada->pagina);            
                // Ahra si reemplazo
                entrada_menos_usada->pid = pid;
                entrada_menos_usada->pagina = nro_pagina;
                entrada_menos_usada->marco = marco;
                entrada_menos_usada->contadorLRU = LRU_counter++;
                //log_info(cpu_logger, "AHORA SE AGREGA el pid <%d>, pag <%d>, marco <%d> - contadorLRU <%d>", entrada_menos_usada->pid, entrada_menos_usada->pagina, entrada_menos_usada->marco, entrada_menos_usada->contadorLRU);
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

    bool tlb_habilitado = (ENTRADAS_TLB > 0);

    if(tlb_habilitado){
        t_TLB *retorno_tlb = buscar_en_TLB(PID, nro_pagina);
        if(retorno_tlb != NULL)
        {
            log_info(cpu_logger, "PID: <%d> - TLB HIT - Pagina: <%d>", PID, nro_pagina);
            log_info(cpu_logger, "Hit Pag %d", nro_pagina);
            if (strcmp(REEMPLAZO_TLB, "LRU") == 0) 
            {
                retorno_tlb->contadorLRU = LRU_counter++; 
            }
            dir_fisica = retorno_tlb->marco * tamanio_pagina + desplazamiento;
            return dir_fisica;
        } else{
            log_info(cpu_logger, "PID: <%d> - TLB MISS - Pagina: <%d>", PID, nro_pagina);
            log_info(cpu_logger, "Miss Pag %d", nro_pagina);
            //consulto a memoria primero y dsp sigo con esto...
        }
    }//aca empieza si esta deshabilitada

    
    //enviarlo a memoria para obtener el marco
    t_paquete *paq_send = malloc(sizeof(t_paquete));// = crear_paquete(OP_MARCO);
    paq_send->op_code = OP_MARCO;
    crear_buffer(paq_send);
    free(paq_send->buffer);
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * (cant_niveles + 1));
    buffer_add_uint32(buffer_send, (uint32_t)PID);
    for(uint32_t nivel = 0; nivel < cant_niveles; nivel++)
    {
        buffer_add_uint32(buffer_send, entradas_nivel[nivel]);
    }
    buffer_send->offset = 0;

    paq_send->buffer = buffer_send;
    //enviar_paquete(paq_send, fd_memoria);
    //int memoria_fd = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    // 1. Enviar op_code
    send(memoria_fd,&(paq_send->op_code), sizeof(uint8_t), 0);
    
    // 2. Enviar tamaño del buffer
    send(memoria_fd, &(paq_send->buffer->size), sizeof(uint32_t), 0);

    // 3. Enviar el contenido real del buffer (stream)
    send(memoria_fd, paq_send->buffer->stream, paq_send->buffer->size, 0);
    eliminar_paquete(paq_send);

    uint32_t marco_de_memoria;
    recv(memoria_fd, &marco_de_memoria, SIZEOF_UINT32, 0);
    log_info(cpu_logger, "PID: <%d> - OBTENER MARCO - Página: <%d> - Marco: <%d>", PID, nro_pagina, marco_de_memoria);
        
    //si aún la tlb no esta llena -> Se lo agrega a la tlb
    if(tlb_habilitado){ //aca continua el tlb miss
        if(list_size(tlb_list) < ENTRADAS_TLB)
        {
            agregar_a_tlb(PID, nro_pagina, marco_de_memoria);
        } else{
             algoritmo_de_sustitucion(PID, nro_pagina, marco_de_memoria);
        }
    }
    dir_fisica = marco_de_memoria * tamanio_pagina + desplazamiento;

    return dir_fisica;
}


t_CACHE_PAG *encontrar_victima_cache()
{
    switch(algoritmo_cache)
    {
        case CLOCK:
            while (true)
            {
                t_CACHE_PAG* candidato = list_get(cache_list, clock_puntero);
                if (candidato->bit_uso == false)
                {
                    //log_info(cpu_logger, "1ra Vuelta - El candidato a ser victima tiene pid:%d , nroPag:%d y Uso:%d",candidato->pid,candidato->nro_pagina,candidato->bit_uso);
                    return candidato;
                } else {
                    candidato->bit_uso = false; 
                    //log_info(cpu_logger, "El bit de uso pasa 0");
                    //log_info(cpu_logger, "Quedando pid:%d , nroPag:%d y Uso:%d",candidato->pid,candidato->nro_pagina,candidato->bit_uso);
                    //log_info(cpu_logger, "Ahora 2da VUELTA");
                    //2do intento
                    clock_puntero = (clock_puntero + 1) % list_size(cache_list);
                }
            }
            break;
        case CLOCK_M:
            while (true) 
            {
                // 1ra Vuelta --> (0,0)
                int inicio = clock_puntero;
                do{
                    t_CACHE_PAG* candidato = list_get(cache_list, clock_puntero);
                    if (candidato->bit_uso == false && candidato->bit_modificado == false) {
                        //log_info(cpu_logger, "1ra Vuelta - victima con la pag:%d", candidato->nro_pagina);
                        return candidato;
                    }
                    clock_puntero = (clock_puntero + 1) % list_size(cache_list);
                } while (clock_puntero != inicio);

                // 2da Vuelta --> (0,1)
                inicio = clock_puntero;
                do{
                    t_CACHE_PAG* candidato = list_get(cache_list, clock_puntero);
                    if (candidato->bit_uso == false && candidato->bit_modificado == true) {
                       //log_info(cpu_logger, "2da Vuelta - victima con la pag:%d", candidato->nro_pagina);
                        return candidato;
                    }
                    candidato->bit_uso = false; 
                    //log_info(cpu_logger, "El bit de uso pasa 0");
                    //log_info(cpu_logger, "Quedando pid:%d , nroPag:%d y Uso:%d | Modificado:%d",candidato->pid,candidato->nro_pagina,candidato->bit_uso,candidato->bit_modificado);
                    clock_puntero = (clock_puntero + 1) % list_size(cache_list);
                } while (clock_puntero != inicio);

                // 3ra Vuelta --> repetir 1ra vuelta
                //log_info(cpu_logger, "Todavia no hay ninguna víctima, repito (0,0)");
            }
            break;
        default:
            log_error(cpu_logger, "Error con el algoritmo de cache\n");
            abort();
            break;
    }
}

t_CACHE_PAG* buscar_en_cache(uint32_t pid, uint32_t nro_pagina)
{
    bool _es_misma_entrada(void *ptr) 
    {
        t_CACHE_PAG *entrada = (t_CACHE_PAG *)ptr;
        return (entrada->pid == pid && entrada->nro_pagina == nro_pagina);
    }

    t_CACHE_PAG* entrada_encontrada = list_find(cache_list, _es_misma_entrada);

    if (entrada_encontrada != NULL) 
    {
        actualizar_uso_cache(entrada_encontrada);
    }
    return entrada_encontrada;
}

void actualizar_uso_cache(t_CACHE_PAG* entrada)
{
        entrada->bit_uso = true;
}


void desalojar_pagina_cache(t_CACHE_PAG* entrada) 
{
    if (entrada->bit_modificado) 
    {
        log_info(cpu_logger, "PID: <%d> - Memory Update - Página: <%d> - Frame: <%d>", entrada->pid, entrada->nro_pagina, entrada->marco_asociado);
        //log_info(cpu_logger, "LA pagina COMPLETA a enviar a memoria es: %s ",entrada->contenido);
        
        // Enviar a Memoria para que escriba los cambios
        t_paquete *paquete_write_back = crear_paquete(OP_WRITE_MEM_PAGE);
        free(paquete_write_back->buffer);
        t_buffer *buffer_write_back = buffer_create(sizeof(uint32_t) * 2 + tamanio_pagina);
        buffer_add_uint32(buffer_write_back, entrada->pid);
        buffer_add_uint32(buffer_write_back, entrada->marco_asociado * tamanio_pagina); 
        buffer_add(buffer_write_back, entrada->contenido, tamanio_pagina); 
        buffer_write_back->offset = 0;

        paquete_write_back->buffer = buffer_write_back;

        //enviar_paquete(paquete_write_back, fd_memoria);
        send(memoria_fd, &(paquete_write_back->op_code), sizeof(uint8_t), 0);
        send(memoria_fd, &(paquete_write_back->buffer->size), sizeof(uint32_t), 0);
        send(memoria_fd, paquete_write_back->buffer->stream, paquete_write_back->buffer->size, 0);
        eliminar_paquete(paquete_write_back);

        char respuesta[3] = {0}; // 2 bytes + '\0' para imprimir como string
        recv(memoria_fd, respuesta, 2, MSG_WAITALL);

        if (strcmp(respuesta, "OK") == 0) {
            log_info(cpu_logger, "Escritura exitosa en Memoria");
        } else {
            log_error(cpu_logger, "Fallo en la escritura de Memoria");
        }

    }
    //Aca elimino la entrada de la lista 
    bool _es_misma_entrada(void *ptr) {
        t_CACHE_PAG *e = (t_CACHE_PAG *)ptr;
        return (e->pid == entrada->pid && e->nro_pagina == entrada->nro_pagina);
    }
    list_remove_and_destroy_by_condition(cache_list, _es_misma_entrada, (void (*)(void *))free_cache_entrada);
}


void free_cache_entrada(t_CACHE_PAG* entrada)
{
    if (entrada->contenido != NULL) 
    {
        free(entrada->contenido);
    }
    free(entrada);
}


void agregar_o_reemplazar_en_cache(uint32_t pid, uint32_t nro_pagina, uint32_t marco, char* contenido_pagina)
{
    //Primero creo la nueva entrada para la cache de pagina
    t_CACHE_PAG *nueva_entrada = malloc(sizeof(t_CACHE_PAG));
    if (nueva_entrada == NULL) 
    {
        log_error(cpu_logger, "Error al asignar memoria para la nueva entrada en cache de pagina.");
        return;
    }

    nueva_entrada->pid = pid;
    nueva_entrada->nro_pagina = nro_pagina;
    nueva_entrada->marco_asociado = marco;

    nueva_entrada->contenido = malloc(tamanio_pagina);
    if (nueva_entrada->contenido == NULL) 
    {
        log_error(cpu_logger, "Error al asignar memoria para el contenido de la página en cache.");
        free(nueva_entrada);
        return;
    }
    //memset(nueva_entrada->contenido,0,tamanio_pagina); //inicializo por las dudass
    memcpy(nueva_entrada->contenido, contenido_pagina, tamanio_pagina);
    //log_info(cpu_logger,"Se agrego una pagina y contiene: %s", nueva_entrada->contenido);
    nueva_entrada->bit_uso = true;
    nueva_entrada->bit_modificado = false;


    //Ahora veo si hay espacio en la cache de paginas para poder asignar la nueva entrada
    if (list_size(cache_list) < ENTRADAS_CACHE)
    {
        list_add(cache_list, nueva_entrada);
        log_info(cpu_logger, "PID <%d> - Cache Add - Pagina: <%d> - Marco: <%d>", pid, nro_pagina, marco);
    } else {
        // Si esta llena debo buscar una victima para cederle el lugar--> algoritmo CLOCK o clock modificado       
        t_CACHE_PAG* victima = encontrar_victima_cache();
        if (victima != NULL) 
        {
            //log_info(cpu_logger, "hay una victima con pid: <%d> y pagina: <%d>", victima->pid, victima->nro_pagina);
            desalojar_pagina_cache(victima);
            //aca recien se agrega a la cache
            list_add(cache_list, nueva_entrada);
            log_info(cpu_logger, "PID <%d> - Cache Add - Pagina: <%d> - Marco: <%d>", pid, nro_pagina, marco);
        } else {
            log_error(cpu_logger, "uhh cache llena y sin encontrar una victima ");
            free_cache_entrada(nueva_entrada); 
        }
    }
}

void limpieza_de_tlb_y_cache()
{
    list_clean_and_destroy_elements(tlb_list, free);
    limpiar_cache();
    log_info(cpu_logger, "Se realizó la limpieza de la TLB y de la CACHÉ ");
}

void limpiar_cache()
{
    pthread_mutex_lock(&mutex_cpu);

    while (!list_is_empty(cache_list)) {
        t_CACHE_PAG* entrada = list_remove(cache_list, 0);
        desalojar_pagina_cache(entrada);
    }

    pthread_mutex_unlock(&mutex_cpu);
}

void limpiar_tlb_y_cache(uint32_t pid)
{
    limpiar_cache_por_pid(pid);
    limpiar_tlb_por_pid(pid);
    log_info(cpu_logger, "Se realizo la limpieza de la tlb y de la caché ");
}

void limpiar_tlb_por_pid(uint32_t pid)
{
    bool _es_pid(void *ptr)
    {
        t_TLB *entrada = (t_TLB *)ptr;
        return entrada->pid ==pid;
    }

    list_remove_and_destroy_all_by_condition(tlb_list, _es_pid, free);
}

void limpiar_cache_por_pid(uint32_t pid) //tengo una funcion que es deaslojar_pagina_cache
{
    pthread_mutex_lock(&mutex_cpu);
    t_list *pagina_a_eliminar = list_create();   //voy a crear una lista donde almacena las paginas a elminar y dsp la otra funcion se encarga de hacerlo

    for (int i = 0; i < list_size(cache_list); i++) {
        t_CACHE_PAG *entrada = list_get(cache_list, i);
        if (entrada->pid == pid) {
            list_add(pagina_a_eliminar, entrada);
        }
    }

    for (int i = 0; i < list_size(pagina_a_eliminar); i++) {
        t_CACHE_PAG *entrada = list_get(pagina_a_eliminar, i);
        desalojar_pagina_cache(entrada);
    }

    list_destroy(pagina_a_eliminar);
    pthread_mutex_unlock(&mutex_cpu);
}