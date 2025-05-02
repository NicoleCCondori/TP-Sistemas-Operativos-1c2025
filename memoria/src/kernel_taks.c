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
        log_info(logger, "Recibido SUSPENDER_PROC ");
        break;
    }

    case OP_DUMP_MEMORY:
    {
        log_info(logger, "Recibido DUMP_MEMORY ");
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

    safe_pcb_add(process_list, pcb, &mutex_process_list);

    // Demorar tiempo y responder
    retardo_respuesta();
    // log obligatorio
    log_info(logger, "## PID: <%d> - Proceso Creado - Tamaño: <%d>", pid, size);

    uint8_t res = SUCCESS;
    send(socket_kernel_mem, &res, SIZEOF_UINT8, 0);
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

    list_destroy_and_destroy_elements(pcb_to_remove->instructions, free_instructions);
    free(pcb_to_remove);
}