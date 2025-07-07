#include "../include/kernel_tasks.h"

void *atenderKernel(void *void_args)
{
    int *socket_kernel_mem = (int *)void_args;

    // Log obligatorio
    log_info(logger, "## Kernel Conectado - FD del socket: <%d>", *socket_kernel_mem);

    uint8_t cod_op;
    recv(*socket_kernel_mem, &cod_op, SIZEOF_UINT8, MSG_WAITALL);

    switch (cod_op)
    {
    case OP_INIT_PROC:
    {
        log_trace(logger, "Recibido INIT_PROC ");
        process_create(*socket_kernel_mem);
        break;
    }
    case OP_FINALIZAR_PROC:
    {
        log_trace(logger, "Recibido FINALIZAR_PROC ");
        finalizar_proceso(*socket_kernel_mem);
        //envio confirmacion de operacion
        int confirmacion = 0;
        enviar_int_mensaje(confirmacion,socket_kernel_mem);
        break;
    }

    case OP_SUSPENDER_PROC:
    {
        log_trace(logger, "Recibido SUSPENDER_PROC ");
        suspender_proceso(*socket_kernel_mem);
        break;
    }

    case OP_DUMP_MEMORY:
    {
        log_info(logger, "Recibido DUMP_MEMORY ");
        break;
    }

    case OP_DESUSPENDER_PROC:
    {
        log_info(logger, "Recibido DESUSPENDER_PROC");
        desuspender_proc(*socket_kernel_mem);
        break;
    }

    default:
        log_warning(logger, "Código de operación desconocido: %d", cod_op);
        break;
    }

    // Se cierra la conexión con el kernel
    close(*socket_kernel_mem);
    free(void_args);

    return NULL;
}

void process_create(int socket_kernel_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    uint32_t size = buffer_read_uint32(paquete->buffer);
    uint32_t str_size;
    char *path_file = buffer_read_string(paquete->buffer, &str_size);
    eliminar_paquete(paquete);
    // cargar PCB recibido.
    t_PCB *pcb = process_initiate(pid, size, path_file);

    // Todo lo que hay que hacer para la tercera entrega iría por acá
    //Intento crear tablas
    pthread_mutex_lock(&mutex_bitmap_marcos);

    if(!crear_tablas_para_proceso(pcb)){
        liberar_pcb(pcb);

        log_error(logger, "Fallo al crear el proceso PID %d: sin memoria suficiente o fuera de límites.", pid);

        uint8_t res = FAILURE;
        send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
        return;
    }

    asignar_marcos_a_paginas(pcb->tabla_raiz);

    pthread_mutex_unlock(&mutex_bitmap_marcos);

    pcb->valido = true;

    safe_pcb_add(process_list, pcb, &mutex_process_list);

    // Demorar tiempo y responder
    retardo_respuesta();
    // log obligatorio
    log_info(logger, "## PID: <%d> - Proceso Creado - Tamaño: <%d>", pid, size);

    uint8_t res = SUCCESS;
    send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
}

void liberar_pcb(t_PCB* pcb) {
    list_destroy_and_destroy_elements(pcb->instructions, free);
    free(pcb);
}


void finalizar_proceso(int socket_kernel_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    eliminar_paquete(paquete);
    t_PCB *pcb_to_remove = safe_pcb_remove(process_list, pid, &mutex_process_list);

    //libero contenido de cada pagina
    if (pcb_to_remove->valido) {
        pthread_mutex_lock(&mutex_bitmap_marcos);
        liberar_marcos_memoria(pcb_to_remove->tabla_raiz);
        pthread_mutex_unlock(&mutex_bitmap_marcos);
    } else {
        pthread_mutex_lock(&mutex_swapfile);
        liberar_marcos_swap(pcb_to_remove->tabla_raiz);
        pthread_mutex_unlock(&mutex_swapfile);
    }

    // 3. Liberar estructura de tabla multinivel
    liberar_tabla_recursiva(pcb_to_remove->tabla_raiz);

    list_destroy_and_destroy_elements(pcb_to_remove->instructions, free_instructions);

    // 5. Log de metricas
    log_metricas_de_proceso(pcb_to_remove);

    free(pcb_to_remove);
}

void loguear_metricas_proceso(t_PCB* pcb) {
    log_info(logger, "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
             pcb->PID,
             pcb->acceso_tabla,
             pcb->instrucciones_solicitadas,
             pcb->bajadas_swap,
             pcb->subidas_memoria,
             pcb->lecturas,
             pcb->escrituras);
}


void suspender_proceso(int socket_kernel_mem){
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    eliminar_paquete(paquete);
    t_PCB *pcb_to_suspend = get_PCB(pid);

    if(pcb_to_suspend->valido){
        mover_proceso_a_swap(pcb_to_suspend);
    }else{
        log_debug(logger, "El proceso de PID <%d> ya se encuentra en swap.", pid);
    }

}


void desuspender_proc(int socket_kernel_mem){
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    eliminar_paquete(paquete);
    t_PCB *pcb = get_PCB(pid);

    int res = FAILURE;

    if (!pcb) {
        log_error(logger, "PID %u no encontrado para desuspender", pid);
        send(socket_kernel_mem, &res, sizeof(int), 0);
        return;
    }

    if(!pcb->valido){

        pthread_mutex_lock(&mutex_bitmap_marcos);
        int libres = contar_marcos_libres();
        if (libres < pcb->cant_pag) {
            log_warn(logger, "PID <%u>: No hay marcos libres suficientes para desuspender (%d disponibles, %d requeridos)", pid, libres, pcb->cant_pag);
            send(socket_kernel_mem, &res, sizeof(int), 0);
            pthread_mutex_unlock(&mutex_bitmap_marcos);
            return;
        }
        pthread_mutex_lock(&mutex_swapfile);
        pthread_mutex_lock(&mutex_memoria_usuario);
        desuspender_proceso(pcb);
        pthread_mutex_unlock(&mutex_memoria_usuario);
        pthread_mutex_unlock(&mutex_swapfile);
        pthread_mutex_unlock(&mutex_bitmap_marcos);

        pcb->valido = true;
        log_info(logger, "PID <%u>: Proceso desuspendido correctamente", pid);
        res = SUCCESS;
        send(socket_kernel_mem, &res, sizeof(int), 0);

    }else{
        log_debug(logger, "El proceso de PID <%d> ya se encuentra en memoria principal.", pid);
        send(socket_kernel_mem, &res, sizeof(int), 0);

    }
}