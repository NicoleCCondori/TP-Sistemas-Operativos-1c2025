#include "../include/cpu_tasks.h"

void atenderCpu(void *void_args)
{
    int *socket_cpu_mem = (int *)void_args;
    log_info(logger, "## CPU Conectado - FD del socket: <%d>", *socket_cpu_mem);

    uint8_t cod_op;
    while (1)
    {
        recv(*socket_cpu_mem, &cod_op, SIZEOF_UINT8, MSG_WAITALL);
        // usleep?? para retardo
        retardo_respuesta();
        switch (cod_op)
        {
        case OP_GET_EXECUTION_CONTEXT:
            log_trace(logger, "Recibido GET_EXEC_CONTEXT de CPU");
            execution_context(*socket_cpu_mem);
            break;
        case OP_GET_INSTRUCTION:
            log_trace(logger, "Recibido GET_INSTRUCTION desde CPU");
            get_instruction(*socket_cpu_mem);
            break;
        case OP_UPDATE_CONTEXT:
            log_trace(logger, "Recibido UPDATE_CONTEXT de CPU");
            update_context(*socket_cpu_mem);
            break;
        case OP_READ_MEM:
            log_trace(logger, "Recibido READ_MEM desde CPU");
            // recibir dirección + tamaño, devolver contenido
            read_mem(*socket_cpu_mem);
            break;
        case OP_WRITE_MEM:
            log_trace(logger, "Recibido WRITE_MEM desde CPU");
            // recibir dirección + tamaño + buffer, escribir y responder OK
            write_mem(*socket_cpu_mem);
            break;
        case OP_MARCO:
            log_trace(logger, "Recibido OP_MARCO de CPU");
            // recibir pid y numero de pagina para dsp enviarle el marco correspondiente
            get_entradas_nivel(*socket_cpu_mem); //--> aca recibo la cantidad de entradas a los niveles, los calculos los hizo el mmu
            // Buscar el marco 1ro en la memoria -> si no esta entonces en 2)SWAP
            // Entregarle el marco a cpu
            // uint32_t marco_a_cpu;
            // send(*socket_cpu_mem, &marco_a_cpu, SIZEOF_UINT32,0);

            break;
        case OP_PEDIR_PAGINA_COMPLETA:
            log_trace(logger, "Recibido OP_PEDIR_PAGINA_COMPLETA de CPU");
            // Lo uso para la cache, esto aparece en el write y read
            // Me debe pasar la pagina completa asi lo puedo poner en la cache de paginas e ir modificandp de ahi
            pedir_pagina_completa(*socket_cpu_mem);
            break;
        case OP_WRITE_MEM_PAGE:
            log_trace(logger, "Recibido OP_WRITE_MEM_PAGE de CPU");
            escribir_pagina_completa(*socket_cpu_mem);
        default:
            // log_warning(logger, "Código de operación desconocido desde CPU: %d", cod_op);
            break;
        }
    }

    // Se cierra la conexión con el cpu
    close(*socket_cpu_mem);
    free(socket_cpu_mem);
    //if (void_args != NULL)
    //    free(void_args);
}

void execution_context(int socket)
{
    // recibir PID:
    t_paquete *paquete_recv = malloc(sizeof(t_paquete));
    crear_buffer(paquete_recv);
    recv(socket, &paquete_recv->buffer->size, SIZEOF_UINT32, MSG_WAITALL);
    paquete_recv->buffer->stream = malloc(paquete_recv->buffer->size);
    recv(socket, paquete_recv->buffer->stream, paquete_recv->buffer->size, MSG_WAITALL);

    uint32_t PID;
    PID = buffer_read_uint32(paquete_recv->buffer);
    eliminar_paquete(paquete_recv);

    // Buscar PC en la memoria y devolverlo
    t_PCB *pcb_aux = safe_pcb_get(PID);
    pcb_aux->instrucciones_solicitadas++;
    send(socket, &pcb_aux->PC, SIZEOF_UINT32, 0);
}

void get_instruction(int socket)
{
    // CPU NOS MANDA, PID, PC.
    t_paquete *paquete_recv = malloc(sizeof(t_paquete));
    crear_buffer(paquete_recv);
    recv(socket, &paquete_recv->buffer->size, SIZEOF_UINT32, MSG_WAITALL);
    int size = paquete_recv->buffer->size;
    paquete_recv->buffer->stream = malloc(size);
    recv(socket, paquete_recv->buffer->stream, paquete_recv->buffer->size, MSG_WAITALL);

    uint32_t PID = buffer_read_uint32(paquete_recv->buffer);
    uint32_t PC = buffer_read_uint32(paquete_recv->buffer);

    eliminar_paquete(paquete_recv);

    t_PCB *pcb_aux = get_PCB(PID);
    pcb_aux->instrucciones_solicitadas++;
    char *instruction = list_get(pcb_aux->instructions, PC);
    //                                        Tamaño PL + tamaño del string  + "\0"
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 + strlen(instruction) + 1);

    buffer_add_string(buffer_send, instruction);
    buffer_send->offset = 0;

    // retardo_respuesta(); //no se accede a mmemoria de usuario se obtiene del pcb

    enviar_buffer(buffer_send, socket);

    buffer_destroy(buffer_send);
    char **args = string_n_split(instruction, 2, " ");
    log_info(logger, "## PID: <%d> - Obtener instrucción: <%d> - Instrucción: <%s> <%s>", PID, PC, args[0], args[1] != NULL ? args[1] : ""); // log obligatorio
    string_array_destroy(args);
}

void update_context(int socket_cpu_mem)
{
    t_paquete *paquete_recv = malloc(sizeof(t_paquete));
    crear_buffer(paquete_recv);

    recv(socket_cpu_mem, &paquete_recv->buffer->size, SIZEOF_UINT32, MSG_WAITALL);
    paquete_recv->buffer->stream = malloc(paquete_recv->buffer->size);
    recv(socket_cpu_mem, paquete_recv->buffer->stream, paquete_recv->buffer->size, MSG_WAITALL);

    uint32_t PID = buffer_read_uint32(paquete_recv->buffer);
    uint32_t PC = buffer_read_uint32(paquete_recv->buffer);
    eliminar_paquete(paquete_recv);

    t_PCB *pcb_aux = safe_pcb_get(PID);
    pcb_aux->PC = PC;
    pcb_aux->instrucciones_solicitadas++;
}

void get_entradas_nivel(int socket_cpu_mem)
{
    t_paquete *paquete_recv = malloc(sizeof(t_paquete));
    crear_buffer(paquete_recv);

    recv(socket_cpu_mem, &paquete_recv->buffer->size, SIZEOF_UINT32, MSG_WAITALL);
    paquete_recv->buffer->stream = malloc(paquete_recv->buffer->size);
    recv(socket_cpu_mem, paquete_recv->buffer->stream, paquete_recv->buffer->size, MSG_WAITALL);

    uint32_t PID = buffer_read_uint32(paquete_recv->buffer);
    log_debug(logger, "PID recibido: %d", PID);
    uint32_t entradas_nivel[cantidad_niveles];
    for (uint32_t nivel = 0; nivel < cantidad_niveles; nivel++)
    {
        entradas_nivel[nivel] = buffer_read_uint32(paquete_recv->buffer);
        log_debug(logger, "Entrada nivel %d: %d", nivel, entradas_nivel[nivel]);
    }
    eliminar_paquete(paquete_recv);

    // buscar el marco...
    t_PCB *pcb = get_PCB(PID);
    pcb->instrucciones_solicitadas++;
    if (pcb == NULL)
    {
        log_error(logger, "PID %d no encontrado.", PID);
        uint32_t marco_invalido = -1;
        send(socket_cpu_mem, &marco_invalido, SIZEOF_UINT32, 0);
        return;
    }

    uint32_t marco = obtener_marco_desde_tabla(pcb, pcb->tabla_raiz, entradas_nivel);
    send(socket_cpu_mem, &marco, SIZEOF_UINT32, 0);
}

void write_mem(int socket_cpu_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_cpu_mem, &paquete->buffer->size, sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_cpu_mem, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    uint32_t direccion_fisica = buffer_read_uint32(paquete->buffer);

    uint32_t longitud;
    char *valor = buffer_read_string(paquete->buffer, &longitud);

    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;
    if (direccion_fisica + longitud > tamanio_memoria)
    {
        log_error(logger, "Escritura fuera de rango: dirección %u, tamaño %u", direccion_fisica, longitud);
        send(socket_cpu_mem, "ER", 2, 0); // Error
    }
    else
    {
        pthread_mutex_lock(&mutex_memoria_usuario);
        pcb->escrituras++;
        retardo_respuesta();
        memcpy(memoria_usuario + direccion_fisica, valor, longitud); // escribir
        pthread_mutex_unlock(&mutex_memoria_usuario);
        log_info(logger, "## PID: <%d> - <Escritura> - Dir. Física: <%u> - Tamaño: <%u>", pid, direccion_fisica, longitud);
        send(socket_cpu_mem, "OK", 2, 0); // OK O SUCCES
    }

    free(valor);
    eliminar_paquete(paquete);
}

void read_mem(int socket_cpu_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_cpu_mem, &paquete->buffer->size, sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_cpu_mem, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    uint32_t direccion_fisica = buffer_read_uint32(paquete->buffer);
    uint32_t tamanio = buffer_read_uint32(paquete->buffer);

    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;

    char *valor = malloc(tamanio + 1);
    pthread_mutex_lock(&mutex_memoria_usuario);
    pcb->lecturas++;
    retardo_respuesta();
    memcpy(valor, memoria_usuario + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memoria_usuario);
    valor[tamanio] = '\0';

    // Log exacto solicitado
    log_info(logger, "## PID: <%d> - <Lectura> - Dir. Física: <%u> - Tamaño: <%u>", pid, direccion_fisica, tamanio);

    send(socket_cpu_mem, valor, tamanio, 0);

    free(valor);
    eliminar_paquete(paquete);
}

void pedir_pagina_completa(int socket_cpu_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    // recibo tamanio y stream del paquete
    recv(socket_cpu_mem, &paquete->buffer->size, sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_cpu_mem, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    uint32_t dir_fisica_base = buffer_read_uint32(paquete->buffer);

    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;

    // validar que la direccion esta dentro del espacio de memoria usuario(manejar posibles errores y avisar a cpu???)
    if (dir_fisica_base + tamanio_pagina > cantidad_marcos * tamanio_pagina)
    {
        log_error(logger, "PID: <%u> - Pedido de página completa con dirección fuera de rango: %u", pid, dir_fisica_base);
        eliminar_paquete(paquete);
        return;
    }

    char *pagina_completa = malloc(tamanio_pagina);
    if (!pagina_completa)
    {
        log_error(logger, "PID: <%u> - No se pudo asignar memoria para la página completa", pid);
        eliminar_paquete(paquete);
        return;
    }

    pthread_mutex_lock(&mutex_memoria_usuario);
    retardo_respuesta();
    pcb->lecturas++;
    memcpy(pagina_completa, (char *)memoria_usuario + dir_fisica_base, tamanio_pagina);
    pthread_mutex_unlock(&mutex_memoria_usuario);

    // char* pagina_con_terminador = malloc(tamanio_pagina + 1);
    // memcpy(pagina_con_terminador, pagina_completa, tamanio_pagina);
    // pagina_con_terminador[tamanio_pagina] = '\0';

    // creo que el problema del seg fault es porque memoria al enviarle basura de contenido, cpu no se da cuenta hasta que tiene que desalojar la pagina(write_mem)
    // ver el contenido que le manda memoria a cpu
    // log_info(logger, "El contenido de la pagina a enviar es %s ", pagina_con_terminador);
    //  Loguear lectura en espacio de usuario con el formato pedido
    log_info(logger, "## PID: <%u> - Dir. Física: <%u> - Tamaño: <%u>  - Contenido de la pag Completa: %s", pid, dir_fisica_base, tamanio_pagina, pagina_completa);

    // Enviar página completa al CPU
    send(socket_cpu_mem, pagina_completa, tamanio_pagina, 0);
    log_info(logger, "Se envio el pedido de pagina completa a cpu");
    // Liberar recursos
    free(pagina_completa);
    eliminar_paquete(paquete);
}

void escribir_pagina_completa(int socket_cpu_mem)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    crear_buffer(paquete);

    recv(socket_cpu_mem, &paquete->buffer->size, sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_cpu_mem, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    uint32_t pid = buffer_read_uint32(paquete->buffer);
    uint32_t direccion_fisica = buffer_read_uint32(paquete->buffer);

    char *valor = malloc(tamanio_pagina);
    buffer_read(paquete->buffer, valor, tamanio_pagina);

    t_PCB *pcb = get_PCB(pid);
    pcb->instrucciones_solicitadas++;
    pthread_mutex_lock(&mutex_memoria_usuario);
    pcb->escrituras++;
    retardo_respuesta();
    memcpy(memoria_usuario + direccion_fisica, valor, tamanio_pagina); // escribir
    pthread_mutex_unlock(&mutex_memoria_usuario);
    log_info(logger, "## PID: <%d> - <Escritura> - Dir. Física: <%u> - Tamaño: <%u> - Pagina Completa: %s", pid, direccion_fisica, tamanio_pagina, valor);
    send(socket_cpu_mem, "OK", 2, 0); // OK O SUCCESS

    free(valor);
    eliminar_paquete(paquete);
}
