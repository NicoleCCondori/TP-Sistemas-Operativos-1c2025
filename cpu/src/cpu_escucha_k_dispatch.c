#include <cpu_escucha_k_dispatch.h>

void cpu_escucha_kernel_dispatch(void *args)
{
    log_info(cpu_logger, "Ingresamos a cpu escucha kernel dispatch");
    int *fd_ = (int *)args;
    while (1)
    {
        log_trace(cpu_logger, "CPU ESPERA EL PID Y EL PC");
        // Recibir el buffer( PID / PC) de kernel
        t_buffer *buffer_received;
        buffer_received = malloc(sizeof(t_buffer));
        buffer_recv(fd_, buffer_received);

        // PID - PC
        uint32_t PID = buffer_read_uint32(buffer_received);
        uint32_t PC = buffer_read_uint32(buffer_received);
        buffer_destroy(buffer_received);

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
            instruccion = fetch(memoria_fd, PID, PC);
            decode_execute(instruccion, PID, PC, fd_kernel_dispatch);
            // update_context(memoria_fd, registro, pid, PC);
            log_info(cpu_logger, "Llegó la instrucción <%s>", instruccion);
            readline("> PARO EL PROGRAMA ");
        }
        close(memoria_fd);
    }
    close(*fd_);
    free(args);
    return NULL;
}

// Recive el pedido de instrucción hecho anteriormente.
char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC)
{
    // Mando(serializar) TID, PID y PC
    t_paquete *paquete_send_inst = crear_paquete(OP_GET_INSTRUCTION);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    enviar_paquete(paquete_send_inst, socket_cliente);
    eliminar_paquete(paquete_send_inst);

    t_buffer *buffer_r;
    buffer_r = malloc(sizeof(t_buffer));
    buffer_recv(socket_cliente, buffer_r);
    // Se recibe el contexto de ejecución.
    uint32_t str_size;
    char *inst = buffer_read_string(buffer_r, &str_size);

    buffer_destroy(buffer_r);
    return inst;
}

char* fetch(int fd_,int pid, int pc){
    // log obligatorio
    log_info(cpu_logger, "## PID: <%d> - FETCH - Program Counter: <%d>", pid, pc);
    return recv_instruction(fd_, pid, pc);
}


void decode_execute(char *instruccion, uint32_t PID, uint32_t PC,int fd){
    char **array = string_split(instruccion, " ");
    t_dictionary *dic = dict_protocol();
    int dic_instruction = dictionary_get(dic, array[0]);

    switch (dic_instruction){
        case OP_NOOP:
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            usleep(10000);
            break;
        case OP_WRITE_MEM:
            uint32_t dir_logica_write = atoi(array[1]);
            char *dato = array[2];
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
        case OP_READ_MEM:
            uint32_t dir_logica_read = atoi(array[1]);
            uint32_t tamanio = atoi(array[2]);
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
        case OP_GOTO:
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
        case OP_IO:
            uint32_t tiempo = atoi(array[1]);
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
        case OP_INIT_PROC:
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
        case OP_DUMP_MEMORY:
            
        case OP_EXIT:
            log_trace(cpu_logger, "## PID: <%d> - Ejecutando: <%s>", PID, array[0]);
            break;
    }
}

t_dictionary *dict_protocol(){
    t_dictionary *dict = dictionary_create();

    dictionary_put(dict, "NOOP", OP_NOOP);
    dictionary_put(dict, "WRITE", OP_WRITE_MEM);
    dictionary_put(dict, "READ", OP_READ_MEM);
    dictionary_put(dict, "GOTO", OP_GOTO);
    dictionary_put(dict, "IO", OP_IO);
    dictionary_put(dict, "INIT_PROC", OP_INIT_PROC);
    dictionary_put(dict, "DUMP_MEMORY", OP_DUMP_MEMORY);
    dictionary_put(dict, "EXIT", OP_EXIT);

    return dict;
}