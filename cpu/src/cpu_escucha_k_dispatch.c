#include <cpu_escucha_k_dispatch.h>
#include <stdarg.h>
int memoria_fd;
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
        //recv(*fd_, &PID, SIZEOF_UINT32, 0);

        t_buffer *buffer_r;
        buffer_r = malloc(sizeof(t_buffer));

        buffer_recv(*fd_, buffer_r);    //deberia recibir el PID y el PC, es kernel quien maneja esto
        //Luego ante cada instruccion se modifica ese PC y ante una syscall o una interrupcion cpu debe mandarle el PC para que kernel lo tenga actualizado 
        buffer_r->offset=0;
        PID = buffer_read_uint32(buffer_r);
        PC = buffer_read_uint32(buffer_r);
        free(buffer_r->stream);
        free(buffer_r);
        //log_info(cpu_logger,"pid:%d , pc: %d recibidos", PID, PC);

        log_trace(cpu_logger, "<%d> RECIBIDO", PID);

        // Conectarse a memoria
        memoria_fd = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        send_handshake(cpu_logger, memoria_fd, "CPU/MEMORIA", CPU_DISPATCH);

        char *instruccion;
        pthread_mutex_lock(&mutex_cpu);
        interrupt = false;
        pthread_mutex_unlock(&mutex_cpu);
        contexto_enviado = false;
        // QUEDA PENDIENTE LA MMU
        while (!check_interrupt())
        {
            instruccion = fetch(memoria_fd, PID, PC);   //
            decode_execute(instruccion, PID, &PC, fd_kernel_dispatch);
            //update_context(memoria_fd, PID, PC);
            //log_info(cpu_logger, "Llegó la instrucción <%s>", instruccion);
        }
        if(!contexto_enviado){  //si se dio una interrupcion y se ejecuto una instruccion se envia el contexto a kernel
            log_debug(cpu_logger, "Interrupción recibida. Enviando contexto al Kernel");
            send_interrupcion_syscall(fd_kernel_dispatch, PID, PC);
        } 
        //limpieza_de_tlb_y_cache();
        //limpiar_tlb_y_cache(PID);
        //si se ejecuto una syscall el contexto ya fue enviado, no interesa la interrupcion de todas formas se pasa a kernel
        //close(memoria_fd);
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
            sleep(1);
            *PC = *PC + 1;
            break;

        case OP_WRITE_MEM:
            dir_logica_write = atoi(array[1]);
            dato = array[2];
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);

            bool cache_habilitada = (ENTRADAS_CACHE > 0);
            
            //Calculos para buscar dentro de la cache
            uint32_t nro_pagina_write = floor(dir_logica_write / tamanio_pagina);
            uint32_t desplazamiento_write = dir_logica_write % tamanio_pagina;
            bool resolvio_cache = false;

            //1ro) Consulto a la cache de paginas / CAche HAblitada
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

                        uint32_t dir_fisica_write = entrada_cache->marco_asociado * tamanio_pagina + desplazamiento_write;
                        log_info(cpu_logger, "PID: <%d> - Acción: ESCRIBIR - Dirección Física: <%u> - Valor: <%s>", PID, dir_fisica_write, dato);
                        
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
                uint32_t marco_obtenido = dir_fisica_write / tamanio_pagina; //me sirve para un la t_cache y se obtiene ppor la mmu y/o la TLB

                
                if(cache_habilitada) //aca empieza la CACHE MISS en donde se pide la pagina completa a memoria y dsp se escribe encima de eso
                {
                    //voy a pedirle a memoria el contenido --> cache miss
                    char* pagina_completa_desde_memoria = malloc(tamanio_pagina);
                    if (pagina_completa_desde_memoria == NULL) 
                    {
                        log_error(cpu_logger, "Error al asignar memoria para la pagina completa para write.");
                        return;
                    }
                    //log_info(cpu_logger, "VOY A PEDIR LA PAGINA COMPLETAA=========");
                    t_paquete *paquete_pedir_pagina = malloc(sizeof(t_paquete));//crear_paquete(OP_PEDIR_PAGINA_COMPLETA);
                    paquete_pedir_pagina->op_code=OP_PEDIR_PAGINA_COMPLETA;
                    crear_buffer(paquete_pedir_pagina);
                    t_buffer *buffer_pedir_pagina = buffer_create(SIZEOF_UINT32 * 2);
                    buffer_add_uint32(buffer_pedir_pagina, (uint32_t)PID);
                    buffer_add_uint32(buffer_pedir_pagina, (uint32_t)dir_fisica_write); // Dirección física del inicio del marco
                    buffer_pedir_pagina->offset=0;

                    paquete_pedir_pagina->buffer = buffer_pedir_pagina;

                    //enviar_paquete(paquete_pedir_pagina, fd_memoria);
                    send(memoria_fd, &(paquete_pedir_pagina->op_code), sizeof(uint8_t), 0);
                    send(memoria_fd, &(paquete_pedir_pagina->buffer->size), sizeof(uint32_t), 0);
                    send(memoria_fd, paquete_pedir_pagina->buffer->stream, paquete_pedir_pagina->buffer->size, 0);

                    eliminar_paquete(paquete_pedir_pagina);

                    //Aca tengo la pagina completa de Memoria
                    recv(memoria_fd, pagina_completa_desde_memoria, tamanio_pagina, MSG_WAITALL);
                    //log_info(cpu_logger, "con marco: %d y tamanio de pagina: %d - Me llego la PAGINA COMPLETA... %s", marco_obtenido, tamanio_pagina, pagina_completa_desde_memoria);
                    //Lo agrego en la cache
                    agregar_o_reemplazar_en_cache(PID, nro_pagina_write, marco_obtenido, pagina_completa_desde_memoria);

                    // Ahora que la pagina esta en cache, realizo la escritura sobre ella
                    t_CACHE_PAG* entrada_actualizada = buscar_en_cache(PID, nro_pagina_write);
                    if (entrada_actualizada != NULL) {
                        if (desplazamiento_write + strlen(dato) + 1 <= tamanio_pagina) {
                            memcpy(entrada_actualizada->contenido + desplazamiento_write, dato, strlen(dato) + 1);
                            //log_info(cpu_logger, "WRITE en cache, el contenido ahora es: %s ",entrada_actualizada->contenido);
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
                    //log_info(cpu_logger, "LA CACHE ESTA DESHABILITADA ");
                    // Solo enviar la escritura a Memoria directamente / cache deshabilitada
                    t_paquete *paquete_write = crear_paquete(OP_WRITE_MEM);
                    t_buffer *buffer_write = buffer_create(sizeof(uint32_t) * 3 + strlen(dato) + 1);

                    buffer_add_uint32(buffer_write, PID);
                    buffer_add_uint32(buffer_write, dir_fisica_write);
                    buffer_add_string(buffer_write, dato);
                    paquete_write->buffer = buffer_write;
                    //enviar_paquete(paquete_write, fd_memoria);
                    send(memoria_fd, &(paquete_write->op_code), sizeof(uint8_t), 0);
                    send(memoria_fd, &(paquete_write->buffer->size), sizeof(uint32_t), 0);
                    send(memoria_fd, paquete_write->buffer->stream, paquete_write->buffer->size, 0);
                    eliminar_paquete(paquete_write);

                    //ESPERAR CONFIRMACION
                    char respuesta[3] = {0};  // 2 caracteres + '\0'
                    recv(memoria_fd, respuesta, sizeof(respuesta) - 1, MSG_WAITALL);  // Leer máximo 2 caracteres
                    respuesta[2] = '\0'; // Seguridad

                    if (strcmp(respuesta, "OK") != 0) {
                        log_error(cpu_logger, "Error al escribir en Memoria: respuesta '%s'", respuesta);
                    } else {
                        log_info(cpu_logger, "Escritura en Memoria confirmada correctamente.");
                    }

                }
                log_info(cpu_logger, "PID: <%d> - Acción: ESCRIBIR - Dirección Física: <%u> - Valor: <%s>", PID, dir_fisica_write, dato);
            }
            *PC = *PC + 1;

            break;
        case OP_READ_MEM:
            dir_logica_read = atoi(array[1]);
            tamanio = atoi(array[2]);
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
            
            bool cache_habilitada_read = (ENTRADAS_CACHE > 0);

            //Calculos para buscar dentro de la cache
            uint32_t nro_pagina_read = floor(dir_logica_read / tamanio_pagina);
            uint32_t desplazamiento_read = dir_logica_read % tamanio_pagina;
            char *valor_leido = NULL;
            
            //Consulto a la cache de paginas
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

                        uint32_t dir_fisica_read = entrada_cache->marco_asociado * tamanio_pagina + desplazamiento_read;
                        log_info(cpu_logger, "PID: <%d> - Acción: LEER - Dirección Física: <%u> - Valor: <%s>", PID, dir_fisica_read, valor_leido);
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

                    //enviar_paquete(paquete_pedir_pagina, fd_memoria);
                    send(memoria_fd, &(paquete_pedir_pagina->op_code), sizeof(uint8_t), 0);
                    send(memoria_fd, &(paquete_pedir_pagina->buffer->size), sizeof(uint32_t), 0);
                    send(memoria_fd, paquete_pedir_pagina->buffer->stream, paquete_pedir_pagina->buffer->size, 0);

                    eliminar_paquete(paquete_pedir_pagina);

                    char* pagina_completa_desde_memoria = malloc(tamanio_pagina);
                    if (pagina_completa_desde_memoria == NULL) {
                        log_error(cpu_logger, "Error al asignar memoria para la página completa ");
                        return;
                    }
                    //Aca tengo la pagina completa de Memoria
                    recv(memoria_fd, pagina_completa_desde_memoria, tamanio_pagina, MSG_WAITALL);
                    
                    //lo agrego en la cache
                    agregar_o_reemplazar_en_cache(PID, nro_pagina_read, marco_obtenido, pagina_completa_desde_memoria);

                    // Ahora que la pagina esta en cache, obtener el valor de ahí
                    valor_leido = malloc(tamanio + 1);
                    // Aprovecho y lo copio de la variable temporal
                    if (desplazamiento_read + tamanio <= tamanio_pagina) {
                        memcpy(valor_leido, pagina_completa_desde_memoria + desplazamiento_read, tamanio);
                    } else {
                        log_error(cpu_logger, "PID: <%d>, la lectura excede la pagina de la cache ", PID);
                        memcpy(valor_leido, pagina_completa_desde_memoria + desplazamiento_read, tamanio); 
                    }
                    valor_leido[tamanio] = '\0'; 
                    retardo_cache();
                    free(pagina_completa_desde_memoria);
                } else {
                    // Cache deshabilitada 
                    t_paquete *paquete_read_memoria = crear_paquete(OP_READ_MEM);
                    t_buffer *buffer_read_memoria = buffer_create(sizeof(uint32_t) * 3);
                    buffer_add_uint32(buffer_read_memoria, PID);
                    buffer_add_uint32(buffer_read_memoria, dir_fisica_read);
                    buffer_add_uint32(buffer_read_memoria, tamanio);
                    paquete_read_memoria->buffer = buffer_read_memoria;

                    //enviar_paquete(paquete_read_memoria, fd_memoria);
                    send(memoria_fd, &(paquete_read_memoria->op_code), sizeof(uint8_t), 0);
                    send(memoria_fd, &(paquete_read_memoria->buffer->size), sizeof(uint32_t), 0);
                    send(memoria_fd, paquete_read_memoria->buffer->stream, paquete_read_memoria->buffer->size, 0);

                    eliminar_paquete(paquete_read_memoria);
                    
                    valor_leido = malloc(tamanio + 1);
                    recv(memoria_fd, valor_leido, tamanio, MSG_WAITALL); //aca solo va estar un cachito de toda la pagina, no la completa
                    valor_leido[tamanio] = '\0' ;
                }

                log_info(cpu_logger, "PID: <%d> - Acción: LEER - Dirección Física: <%d> - Valor: <%s>", PID, dir_fisica_read, valor_leido); //Acá paso lo mismo cn el valor ya que se lo envía la memoria. 1ro debo convertir la dir. logica a fisica y ahí enviarselo a Memoria; y la rta sería el valor
            }
            
            if(valor_leido == NULL)
            {
                log_error(cpu_logger, "PID: <%d> No se pudo obtener el valor ", PID);
            }
            free(valor_leido);
            *PC = *PC + 1;
            break;

        case OP_GOTO:
            *PC = atoi(array[1]) - 1;
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s", PID, array[0], array[1]);
            *PC = *PC + 1;
            break;

        case OP_IO: //se bloquea el proceso debo enviar a kernel(mandar pid y pc)
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s",PID, array[0], array[1], array[2]);
            *PC = *PC + 1; 
            send_io_syscall(fd_kernel_dispatch, PID, *PC, array[1], (uint32_t)atoi(array[2]));
            break;

        case OP_INIT_PROC:  //no implica cambio de estado, se manda la instruccion y sigue ejecutando
            nombre_arch = array[1];
            tamanio_mem = atoi(array[2]);
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
            send_init_proc_syscall(fd_kernel_dispatch, array[1], tamanio_mem);
            *PC = *PC +1;
            break;

        case OP_DUMP_MEMORY:    //bloquea el proceso debo pasar a kernel(mandar pid y pc)
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            *PC = *PC + 1; 
            send_dump_memory_syscall(fd_kernel_dispatch, PID, *PC);
            break;

        case OP_EXIT:   //finaliza proceso debo pasar a kernel
            log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            send_exit_syscall(fd_kernel_dispatch, PID, *PC);
            break;

        default:
            log_warning(cpu_logger, "Código de operación desconocido");
            *PC = *PC+1;
            break;
    }
    string_array_destroy(array);
    free(instruccion);
    //*PC = *PC + 1;
}



void send_interrupcion_syscall(int client_dispatch_fd, uint32_t PID, uint32_t PC){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)OP_RESPUESTA_INTERRUPCION;

    t_buffer* buffer = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer, PID);
    buffer_add_uint32(buffer, PC);
    buffer->offset = 0;
    paquete->buffer = buffer;

    send(client_dispatch_fd, &(paquete->op_code), sizeof(uint8_t), 0);

    // 2. Enviar el tamaño del buffer
    send(client_dispatch_fd, &(paquete->buffer->size), sizeof(uint32_t), 0);

    // 3. Enviar el contenido del buffer
    send(client_dispatch_fd, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);

}

void send_exit_syscall(int client_dispatch_fd, uint32_t PID, uint32_t PC){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)OP_EXIT;

    t_buffer* buffer = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer, PID);
    buffer_add_uint32(buffer, PC);
    buffer->offset = 0;
    paquete->buffer = buffer;

    send(client_dispatch_fd, &(paquete->op_code), sizeof(uint8_t), 0);

    // 2. Enviar el tamaño del buffer
    send(client_dispatch_fd, &(paquete->buffer->size), sizeof(uint32_t), 0);

    // 3. Enviar el contenido del buffer
    send(client_dispatch_fd, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);

    contexto_enviado = true;
    pthread_mutex_lock(&mutex_cpu);
    interrupt = true;
    pthread_mutex_unlock(&mutex_cpu);
}

void send_dump_memory_syscall(int client_dispatch_fd, uint32_t PID, uint32_t PC){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)OP_DUMP_MEMORY;

    t_buffer* buffer = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer, PID);
    buffer_add_uint32(buffer, PC);
    buffer->offset = 0;
    paquete->buffer = buffer;

    send(client_dispatch_fd, &(paquete->op_code), sizeof(uint8_t), 0);

    // 2. Enviar el tamaño del buffer
    send(client_dispatch_fd, &(paquete->buffer->size), sizeof(uint32_t), 0);

    // 3. Enviar el contenido del buffer
    send(client_dispatch_fd, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);

    contexto_enviado = true;
    pthread_mutex_lock(&mutex_cpu);
    interrupt = true;
    pthread_mutex_unlock(&mutex_cpu);

}

void send_init_proc_syscall(int client_dispatch_fd, char *archivo, uint32_t tamanio)
{   
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)OP_INIT_PROC;
    
    t_buffer *buffer = buffer_create(SIZEOF_UINT32 + sizeof(uint32_t) + string_length(archivo) + 1);
    buffer_add_uint32(buffer, tamanio);
    buffer_add_string(buffer, archivo);
    buffer->offset = 0;
    paquete->buffer = buffer;

   // 1. Enviar el código de operación
    send(client_dispatch_fd, &(paquete->op_code), sizeof(uint8_t), 0);

    // 2. Enviar el tamaño del buffer
    send(client_dispatch_fd, &(paquete->buffer->size), sizeof(uint32_t), 0);

    // 3. Enviar el contenido del buffer
    send(client_dispatch_fd, paquete->buffer->stream, paquete->buffer->size, 0);

    eliminar_paquete(paquete);

    // Esperar respuesta del kernel
    uint8_t respuesta;
    recv(client_dispatch_fd, &respuesta, sizeof(uint8_t), MSG_WAITALL);

    if (respuesta == SUCCESS)
        log_info(cpu_logger, "INIT_PROC enviado exitosamente");
    else
        log_error(cpu_logger, "Kernel falló al crear el proceso");

}

void send_io_syscall(int client_dispatch_fd, uint32_t pid, uint32_t pc, const char* io_name, uint32_t time){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)OP_IO;
    
    t_buffer *buffer = buffer_create(sizeof(uint32_t)*4 + string_length((char*)io_name) + 1);
    buffer_add_uint32(buffer, pid);
    buffer_add_uint32(buffer, pc);
    buffer_add_string(buffer, (char*)io_name);
    buffer_add_uint32(buffer, time);
    buffer->offset=0;
    paquete->buffer=buffer;
    // 2) Enviar el opcode
    uint8_t op = (uint8_t)OP_IO;
    send(client_dispatch_fd, &(paquete->op_code), sizeof(op), 0);

    // 3) Enviar el tamaño del buffer
    send(client_dispatch_fd, &(paquete->buffer->size), sizeof(buffer->size), 0);

    // 4) Enviar el contenido del buffer
    send(client_dispatch_fd, paquete->buffer->stream, buffer->size, 0);

    // 5) Limpiar memoria local
    eliminar_paquete(paquete);
    // 6) Marcar que desalojás la CPU y disparás interrupción
    contexto_enviado = true;
    pthread_mutex_lock(&mutex_cpu);
    interrupt = true;
    pthread_mutex_unlock(&mutex_cpu);

}
