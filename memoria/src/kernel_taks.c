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
        // envio confirmacion de operacion
        // int confirmacion = 0;
        // enviar_int_mensaje(confirmacion,socket_kernel_mem);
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
        dump_memory(*socket_kernel_mem);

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
    if (socket_kernel_mem != NULL)
        free(socket_kernel_mem);
    //if (void_args != NULL)
    //    free(void_args);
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
    char *file_name = buffer_read_string(paquete->buffer, &str_size);
    eliminar_paquete(paquete);
    log_debug(logger, "recibido: PID-%d, size-%d, path-%s", pid, size, file_name);

    // cargar PCB recibido.
    t_PCB *pcb = process_initiate(pid, size, file_name);
    free(file_name);
    // Todo lo que hay que hacer para la tercera entrega iría por acá
    // Intento crear tablas
    if (pcb->size > 0)
    {
        pthread_mutex_lock(&mutex_bitmap_marcos);

        if (!crear_tablas_para_proceso(pcb))
        {
            liberar_pcb(pcb);

            log_error(logger, "Fallo al crear el proceso PID %d: sin memoria suficiente o fuera de límites.", pid);

            uint8_t res = FAILURE;
            retardo_respuesta();
            send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
            pthread_mutex_unlock(&mutex_bitmap_marcos);

            return;
        }

        asignar_marcos_a_paginas(pcb, pcb->tabla_raiz);

        pthread_mutex_unlock(&mutex_bitmap_marcos);

        pcb->valido = true;
        safe_pcb_add(process_list, pcb, &mutex_process_list);
    }
    else
    {
        pcb->valido = true;
        pcb->tabla_raiz = NULL;
        safe_pcb_add(process_list, pcb, &mutex_process_list);
    }
    // Demorar tiempo y responder : el retardo se ubica cada vez que se accede a una tabla de paginas(en este caso en asignar_marcos_a_pagina())
    retardo_respuesta(); // Lo vuelvo a poner porque la instrucción en sí también tiene retraso.
    // log obligatorio
    log_info(logger, "## PID: <%d> - Proceso Creado - Tamaño: <%d>", pid, size);

    uint8_t res = SUCCESS;
    send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
}

void liberar_pcb(t_PCB *pcb)
{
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
    log_debug(logger, "REcibido proceso a eliminar de PID: %d", pid);
    eliminar_paquete(paquete);
    t_PCB *pcb_to_remove = safe_pcb_remove(process_list, pid, &mutex_process_list);
    pcb_to_remove->instrucciones_solicitadas++;
    log_debug(logger, "Sumo: %d", pcb_to_remove->instrucciones_solicitadas);

    // libero contenido de cada pagina
    if (pcb_to_remove->valido)
    {
        //log_info(logger, "Libero marcos memoria");
        pthread_mutex_lock(&mutex_bitmap_marcos);
        //log_info(logger, "Accedo a liiberar marcos memoria");
        liberar_marcos_memoria(pcb_to_remove->tabla_raiz);
        //log_info(logger, "Salfo de liiberar marcos memoria");
        pthread_mutex_unlock(&mutex_bitmap_marcos);
        //log_info(logger, "Libero marcos memoria exitoso");
    }
    else
    {
        pthread_mutex_lock(&mutex_swapfile);
        liberar_marcos_swap(pcb_to_remove->tabla_raiz);
        pthread_mutex_unlock(&mutex_swapfile);
    }
    log_debug(logger, "Liberando tablas");

    // 3. Liberar estructura de tabla multinivel
    liberar_tabla_recursiva(pcb_to_remove->tabla_raiz);

    list_destroy_and_destroy_elements(pcb_to_remove->instructions, free_instructions);

    // 5. Log de metricas
    loguear_metricas_proceso(pcb_to_remove);

    free(pcb_to_remove);

    uint8_t res = SUCCESS;
    retardo_respuesta();
    send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
}

void loguear_metricas_proceso(t_PCB *pcb)
{
    log_info(logger, "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: <%d>; Inst.Sol.: <%d>; SWAP: <%d>; Mem.Prin.: <%d>; Lec.Mem.: <%d>; Esc.Mem.: <%d>",
             pcb->PID,
             pcb->acceso_tabla,
             pcb->instrucciones_solicitadas,
             pcb->bajadas_swap,
             pcb->subidas_memoria,
             pcb->lecturas,
             pcb->escrituras);
}

void suspender_proceso(int socket_kernel_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);
    paquete->buffer->offset = 0;
    uint32_t pid = buffer_read_uint32(paquete->buffer);
    eliminar_paquete(paquete);
    t_PCB *pcb_to_suspend = get_PCB(pid);

    pcb_to_suspend->instrucciones_solicitadas++;
    uint8_t res = SUCCESS;

    if (pcb_to_suspend->size > 0)
    {
        if (pcb_to_suspend->valido)
        {

            mover_proceso_a_swap(pcb_to_suspend);
        }
        else
        {
            log_debug(logger, "El proceso de PID <%d> ya se encuentra en swap.", pid);
            res = FAILURE;
        }
    }
    retardo_respuesta();
    send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
}

void desuspender_proc(int socket_kernel_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    eliminar_paquete(paquete);
    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;
    int res = FAILURE;

    if (!pcb)
    {
        log_error(logger, "PID %u no encontrado para desuspender", pid);
        send(socket_kernel_mem, &res, sizeof(int), 0);
        return;
    }

    if (pcb->size > 0)
    {
        if (!pcb->valido)
        {

            pthread_mutex_lock(&mutex_bitmap_marcos);
            int libres = contar_marcos_libres();
            if (libres < pcb->cant_pag)
            {
                log_warning(logger, "PID <%u>: No hay marcos libres suficientes para desuspender (%d disponibles, %d requeridos)", pid, libres, pcb->cant_pag);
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
            log_debug(logger, "PID <%u>: Proceso desuspendido correctamente", pid);
            res = SUCCESS;
            retardo_respuesta();
            send(socket_kernel_mem, &res, sizeof(int), 0);
        }
        else
        {
            log_debug(logger, "El proceso de PID <%d> ya se encuentra en memoria principal.", pid);
            send(socket_kernel_mem, &res, sizeof(int), 0);
        }
    }
    else
    {
        res = SUCCESS;
        retardo_respuesta();
        send(socket_kernel_mem, &res, sizeof(int), 0);
    }
}

void dump_memory(int socket_kernel_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_kernel_mem, &(paquete->buffer->size), SIZEOF_UINT32, 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_kernel_mem, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    log_debug(logger, "PID:%d", pid);
    eliminar_paquete(paquete);

    log_info(logger, "## PID: <%u> - Memory Dump solicitado", pid);

    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;

    int res = FAILURE;

    if (!pcb || !pcb->valido)
    {
        log_error(logger, "No se encontró el PCB o no está en memoria para PID <%u>", pid);
        send(socket_kernel_mem, &res, sizeof(int), 0);
        return;
    }

    // Calcular tamaño total
    size_t size_total = pcb->cant_pag * tamanio_pagina;
    char *buffer = malloc(size_total);

    if (!buffer)
    {
        log_error(logger, "No se pudo reservar memoria para el dump del PID <%u>", pid);
        send(socket_kernel_mem, &res, sizeof(int), 0);
        return;
    }

    // Copiar contenido de memoria
    // tengo dudas sobre el mutex, si ningun otro proceso puede acceder al espacio de este proceso no seria necesario???
    pthread_mutex_lock(&mutex_memoria_usuario);
    size_t offset = 0;
    copiar_paginas_a_buffer(pcb, pcb->tabla_raiz, buffer, &offset);
    pthread_mutex_unlock(&mutex_memoria_usuario);

    // Crear nombre de archivo
    // time_t now = time(NULL);
    char *timestamp = temporal_get_string_time("%d-%m-%y_%H-%M-%S-%MS");
    char path_final[256];
    snprintf(path_final, sizeof(path_final), "%s/%u-%s.dmp", dump_path, pid, timestamp);

    free(timestamp);

    FILE *archivo = fopen(path_final, "wb");
    if (!archivo)
    {
        log_error(logger, "No se pudo crear el archivo dump para PID <%u>", pid);
        free(buffer);
        send(socket_kernel_mem, &res, sizeof(int), 0);
        return;
    }

    fwrite(buffer, size_total, 1, archivo);
    fclose(archivo);
    free(buffer);

    res = SUCCESS;
    retardo_respuesta();
    send(socket_kernel_mem, &res, sizeof(int), 0);
}