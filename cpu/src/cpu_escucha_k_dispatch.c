#include <cpu_escucha_k_dispatch.h>
#include <stdarg.h>

void cpu_escucha_kernel_dispatch(void *args)
{
    log_info(cpu_logger, "Ingresamos a cpu escucha kernel dispatch");
    int *fd_ = (int *)args;
    while (1)
    {
        log_trace(cpu_logger, "CPU ESPERA EL PID");
        // Recibir el buffer( PID) de kernel
        // PID
        uint32_t PID;
        uint32_t PC;
        recv(*fd_, &PID, SIZEOF_UINT32, 0);
        log_trace(cpu_logger, "<%d> RECIBIDO", PID);

        // Conectarse a memoria
        int memoria_fd = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        send_handshake(cpu_logger, memoria_fd, "CPU/MEMORIA", CPU_DISPATCH);

        char *instruccion;
        pthread_mutex_lock(&mutex_cpu);
        interrupt = false;
        pthread_mutex_unlock(&mutex_cpu);
        // QUEDA PENDIENTE LA MMU
        while (!check_interrupt())
        {
            instruccion = fetch(memoria_fd, PID, &PC);
            decode_execute(instruccion, PID, &PC, fd_kernel_dispatch);
            update_context(memoria_fd, PID, PC);
            log_info(cpu_logger, "Llegó la instrucción <%s>", instruccion);
        }
        close(memoria_fd);
    }
    close(*fd_);
    free(args);
}

void decode_execute(char *instruccion, uint32_t PID, uint32_t *PC, int fd_kernel_dispatch)
{
    char **array = string_split(instruccion, " ");
    op_codigo_t dic_instruction = (op_codigo_t)dictionary_get(dict, array[0]);

    uint32_t dir_logica_write, dir_logica_read, tamanio, tiempo, tamanio_mem;
    char *dato = NULL;
    char *nombre_arch = NULL;

    switch (dic_instruction)
    {
    case OP_NOOP:
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
        // No se hace nada
        break;

    case OP_WRITE_MEM:
        dir_logica_write = atoi(array[1]);
        dato = array[2];
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);

        //consulto a la cache de paginas
        bool cache_habilitada = (ENTRADAS_CACHE > 0);
        uint32_t nro_pagina_write = floor(dir_logica_write / tamanio_pagina);
        uint32_t desplazamiento_write = dir_logica_write % tamanio_pagina;
        bool resolvio_cache = false;
        if (cache_habilitada)
        {
            t_CACHE_PAG* entrada_cache = buscar_en_cache(PID, nro_pagina_write);
            if (entrada_cache != NULL) 
            {
                log_info(cpu_logger, "PID: <%d> - Cache Hit - Pagina: <%d>", PID, nro_pagina_write);
                //OJO el contenido no debe exceder el tamanio de la pag
                if (desplazamiento_write + strlen(dato) + 1 <= tamanio_pagina)
                {
                    memcpy(entrada_cache->contenido + desplazamiento_write, dato, strlen(dato) + 1);
                    entrada_cache->bit_modificado = true; //ya que se escribe encima
                    actualizar_uso_cache(entrada_cache);
                    retardo_cache();
                    resolvio_cache = true;
                } else {
                    log_warning(cpu_logger, "pid <%d> , excede el tamanio de la pagina de cache", PID);
                }  
            } else {
                log_info(cpu_logger, "PID: <%d> - Cache Miss - Pagina: <%d>", PID, nro_pagina_write);
                //esto va a estar relacionado ya con la mmu y con el marco
            }
        }
        
        if(!resolvio_cache)
        {
            uint32_t dir_fisica_write = mmu(PID, dir_logica_write);
            uint32_t marco_obtenido = dir_fisica_write / tamanio_pagina; //me sirve para un la t_cache

            if(cache_habilitada)
            {
                //voy a pedirle a memoria el contenido --> cache miss
                char* pagina_completa_desde_memoria = malloc(tamanio_pagina);
                if (pagina_completa_desde_memoria == NULL) 
                {
                    log_error(cpu_logger, "Error al asignar memoria para la pagina completa para write.");
                    return;
                }
                
                t_paquete *paquete_pedir_pagina = crear_paquete(OP_PEDIR_PAGINA_COMPLETA);
                t_buffer *buffer_pedir_pagina = buffer_create(sizeof(uint32_t) * 2);
                buffer_add_uint32(buffer_pedir_pagina, PID);
                buffer_add_uint32(buffer_pedir_pagina, marco_obtenido * tamanio_pagina); // Dirección física del inicio del marco
                paquete_pedir_pagina->buffer = buffer_pedir_pagina;
                enviar_paquete(paquete_pedir_pagina, fd_memoria);
                eliminar_paquete(paquete_pedir_pagina);

                //Aca tengo la pagina completa de Memoria
                recv(fd_memoria, pagina_completa_desde_memoria, tamanio_pagina, 0);
                
                //Lo agrego en la cache
                agregar_o_reemplazar_en_cache(PID, nro_pagina_write, marco_obtenido, pagina_completa_desde_memoria);

                // Ahora que la pagina esta en cache, realizo la escritura sobre ella
                t_CACHE_PAG* entrada_actualizada = buscar_en_cache(PID, nro_pagina_write);
                if (entrada_actualizada != NULL) {
                    if (desplazamiento_write + strlen(dato) + 1 <= tamanio_pagina) {
                        memcpy(entrada_actualizada->contenido + desplazamiento_write, dato, strlen(dato) + 1);
                        entrada_actualizada->bit_modificado = true;
                        actualizar_uso_cache(entrada_actualizada);
                        retardo_cache();
                    } else {
                        log_error(cpu_logger, "pid: <%d> excede el tamanio de la pagina de cache para escribir", PID);
                    }
                } else {
                    log_error(cpu_logger, "pid: <%d>, No se encontro la pagina en la cache, estoy en cache-miss del write", PID);
                }
                free(pagina_completa_desde_memoria);
            } else {
                // Solo enviar la escritura a Memoria directamente / cache deshabilitada
                log_info(cpu_logger, "PID: <%d> - Acción: ESCRIBIR - Dirección Física: <%u> - Valor: <%s>", PID, dir_fisica_write, dato);
                t_paquete *paquete_write = crear_paquete(OP_WRITE_MEM);
                t_buffer *buffer_write = buffer_create(sizeof(uint32_t) * 2 + strlen(dato) + 1);

                buffer_add_uint32(buffer_write, PID);
                buffer_add_uint32(buffer_write, dir_fisica_write);
                buffer_add_string(buffer_write, dato);
                paquete_write->buffer = buffer_write;
                enviar_paquete(paquete_write, fd_memoria);
                eliminar_paquete(paquete_write);

                //ESPERAR CONFIRMACION
                char respuesta[3] = {0};  // 2 caracteres + '\0'
                recv(fd_memoria, respuesta, sizeof(respuesta) - 1, 0);  // Leer máximo 2 caracteres
                respuesta[2] = '\0'; // Seguridad

                if (strcmp(respuesta, "OK") != 0) {
                    log_error(cpu_logger, "Error al escribir en Memoria: respuesta '%s'", respuesta);
                } else {
                    log_info(cpu_logger, "Escritura en Memoria confirmada correctamente.");
                }

            }
        }
        break;
    case OP_READ_MEM:
        dir_logica_read = atoi(array[1]);
        tamanio = atoi(array[2]);
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
        
        //consulto a la cache de paginas
        bool cache_habilitada_read = (ENTRADAS_CACHE > 0);
        uint32_t nro_pagina_read = floor(dir_logica_read / tamanio_pagina);
        uint32_t desplazamiento_read = dir_logica_read % tamanio_pagina;
        char *valor_leido = NULL;
        
        if (cache_habilitada_read) {
            t_CACHE_PAG* entrada_cache = buscar_en_cache(PID, nro_pagina_read);
            if (entrada_cache != NULL) {
                log_info(cpu_logger, "PID: <%d> - Cache Hit - Pagina: <%u>", PID, nro_pagina_read);
                if (desplazamiento_read + tamanio <= tamanio_pagina) 
                {
                    valor_leido = malloc(tamanio + 1);
                    memcpy(valor_leido, entrada_cache->contenido + desplazamiento_read, tamanio);
                    valor_leido[tamanio] = '\0';
                    actualizar_uso_cache(entrada_cache);
                    retardo_cache();
                } else {
                    log_warning(cpu_logger, "pid: <%d> - excede el tamanio de la pagina de cache para leer ", PID);
                }
            } else {
                log_info(cpu_logger, "PID: <%d> - Cache Miss - Pagina: <%u>", PID, nro_pagina_read);
            }
        }
        
        if (valor_leido == NULL) { //esto es para cache- miss o cache deshabilitada
            uint32_t dir_fisica_read = mmu(PID, dir_logica_read);
            uint32_t marco_obtenido = dir_fisica_read / tamanio_pagina;

            if (cache_habilitada_read) {

                //le pido a memoria la pagina completa --> cache miss para read

                t_paquete *paquete_pedir_pagina = crear_paquete(OP_PEDIR_PAGINA_COMPLETA);
                t_buffer *buffer_pedir_pagina = buffer_create(sizeof(uint32_t) * 2);
                buffer_add_uint32(buffer_pedir_pagina, PID);
                buffer_add_uint32(buffer_pedir_pagina, marco_obtenido * tamanio_pagina); 
                paquete_pedir_pagina->buffer = buffer_pedir_pagina;
                enviar_paquete(paquete_pedir_pagina, fd_memoria);
                eliminar_paquete(paquete_pedir_pagina);

                char* pagina_completa_desde_memoria = malloc(tamanio_pagina);
                if (pagina_completa_desde_memoria == NULL) {
                     log_error(cpu_logger, "Error al asignar memoria para la página completa ");
                     return;
                }
                //Aca tengo la pagina completa de Memoria
                recv(fd_memoria, pagina_completa_desde_memoria, tamanio_pagina, 0);
                
                //lo agrego en la cache
                agregar_o_reemplazar_en_cache(PID, nro_pagina_read, marco_obtenido, pagina_completa_desde_memoria);

                // Ahora que la pagina esta en cache, obtener el valor de ahí
                valor_leido = malloc(tamanio + 1);
                // Si ya agregamos la pagina completa a caché, podemos leer de pagina_completa_desde_memoria
                // o buscarla en cache y leer de la entrada. Por simplicidad, leer del buffer recibido temporal.
                if (desplazamiento_read + tamanio <= tamanio_pagina) {
                     memcpy(valor_leido, pagina_completa_desde_memoria + desplazamiento_read, tamanio);
                } else {
                     log_error(cpu_logger, "PID: <%d>, la lectura excede la pagina de la cache ", PID);
                     // Esto es un error lógico si `tamanio` excede los límites de `tamanio_pagina`
                     // si la solicitud es solo para una única página. Se intentará copiar de todas formas.
                     memcpy(valor_leido, pagina_completa_desde_memoria + desplazamiento_read, tamanio); 
                }
                valor_leido[tamanio] = '\0'; 
                retardo_cache();
                free(pagina_completa_desde_memoria);
            } else {
                // Cache deshabilitada 
                log_info(cpu_logger, "PID: <%d> - Acción: LEER - Dirección Física: <%u> - Tamaño: <%u>", PID, dir_fisica_read, tamanio);
                t_paquete *paquete_read_memoria = crear_paquete(OP_READ_MEM);
                t_buffer *buffer_read_memoria = buffer_create(sizeof(uint32_t) * 3);
                buffer_add_uint32(buffer_read_memoria, PID);
                buffer_add_uint32(buffer_read_memoria, dir_fisica_read);
                buffer_add_uint32(buffer_read_memoria, tamanio);
                paquete_read_memoria->buffer = buffer_read_memoria;
                enviar_paquete(paquete_read_memoria, fd_memoria);
                eliminar_paquete(paquete_read_memoria);
                
                valor_leido = malloc(tamanio + 1);
                recv(fd_memoria, valor_leido, tamanio, 0); //aca solo va estar un cachito de toda la pagina, no la completa
                valor_leido[tamanio] = '\0';
            }

            log_info(cpu_logger, "PID: <%d> - Acción: LEER - Dirección Física: <%d> - Valor: <%s>", PID, dir_fisica_read, valor_leido); //Acá paso lo mismo cn el valor ya que se lo envía la memoria. 1ro debo convertir la dir. logica a fisica y ahí enviarselo a Memoria; y la rta sería el valor
        }
        
        if(valor_leido == NULL)
        {
            log_error(cpu_logger, "PID: <%d> No se pudo obtener el valor ", PID);
        }
        free(valor_leido);
        break;

    case OP_GOTO:
        *PC = atoi(array[1]) - 1;
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s", PID, array[0], array[1]);
        break;

    case OP_IO:
        char *nombre_io = array[1];
        tiempo = atoi(array[2]);
        interrupt = true;
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
        send_syscall(OP_IO, fd_kernel_dispatch, tiempo, nombre_io);
        break;

    case OP_INIT_PROC:
        nombre_arch = array[1];
        tamanio_mem = atoi(array[2]);
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
        send_syscall(OP_INIT_PROC, fd_kernel_dispatch, array[1], array[2]);
        break;

    case OP_DUMP_MEMORY:
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
        send_syscall(OP_DUMP_MEMORY, fd_kernel_dispatch);
        break;

    case OP_EXIT:
        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
        send_syscall(OP_EXIT, fd_kernel_dispatch);
        break;

    default:
        log_warning(cpu_logger, "Código de operación desconocido");
        break;
    }
    *PC = *PC + 1;
}

void send_syscall(op_codigo_t opcode, int client_dispatch_fd, ...)
{
    t_paquete *paquete_syscall = crear_paquete(opcode);
    t_buffer *buffer = NULL;
    // t_buffer *buffer = buffer_create(SIZEOF_UINT32 * param_count);

    // CAda parametro se va agregar al buffer
    va_list args;
    va_start(args, client_dispatch_fd);

    switch (opcode)
    {
    case OP_IO:
        int time = va_arg(args, int);
        char *IO_name = va_arg(args, char *);
        buffer = buffer_create(SIZEOF_UINT32 * 2 + string_length(IO_name) + 1);
        buffer_add_string(buffer, IO_name);
        buffer_add_uint32(buffer, (uint32_t)time);
        break;
    case OP_INIT_PROC:
        int size = va_arg(args, int);
        int PID = va_arg(args, int);
        buffer = buffer_create(SIZEOF_UINT32 * 2);
        buffer_add_uint32(buffer, (uint32_t)size);
        buffer_add_uint32(buffer, (uint32_t)PID);
        break;
    case OP_DUMP_MEMORY:
        break;
    case OP_EXIT:
        break;
    default:
        log_error(cpu_logger, "Algo salió mal al mandar la syscall");
        abort();
    }

    va_end(args);

    buffer->offset = 0;
    paquete_syscall->buffer = buffer;
    enviar_paquete(paquete_syscall, client_dispatch_fd);
    eliminar_paquete(paquete_syscall);
}

