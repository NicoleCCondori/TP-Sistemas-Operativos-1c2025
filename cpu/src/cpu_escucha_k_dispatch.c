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
        uint32_t dir_fisica_write = mmu(PID, dir_logica_write);

        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
        log_info(cpu_logger, "PID: <%d> - Acción: ESCRIBIR - Dirección Física: <%d> - Valor: <%s>", PID, dir_fisica_write, dato); 

        //enviar esto a memoria
        t_paquete *paquete_write = crear_paquete(OP_WRITE_MEM);
        t_buffer *buffer_write = buffer_create(SIZEOF_UINT32 * 2 + strlen(dato) + 1);
        buffer_add_uint32(buffer_write, (uint32_t)PID);
        buffer_add_uint32(buffer_write, (uint32_t)dir_fisica_write);
        buffer_add_string(buffer_write, dato);
        buffer_write->offset = 0;

        paquete_write->buffer = buffer_write;
        enviar_paquete(paquete_write, fd_memoria);
        eliminar_paquete(paquete_write);
        break;

    case OP_READ_MEM:
        dir_logica_read = atoi(array[1]);
        tamanio = atoi(array[2]);
        uint32_t dir_fisica_read = mmu(PID, dir_logica_read);

        log_info(cpu_logger, "## PID: <%d> - Ejecutando: <%s> - %s %s", PID, array[0], array[1], array[2]);
        //enviar esto a memoria para que me devuelva el valor
        t_paquete *paquete_read = crear_paquete(OP_READ_MEM);
        t_buffer *buffer_read = buffer_create(SIZEOF_UINT32 * 3);
        buffer_add_uint32(buffer_read, (uint32_t)PID);
        buffer_add_uint32(buffer_read, (uint32_t)dir_fisica_read);
        buffer_add_uint32(buffer_read, (uint32_t)tamanio);
        buffer_read->offset = 0;

        paquete_read->buffer = buffer_read;
        enviar_paquete(paquete_read, fd_memoria);
        eliminar_paquete(paquete_read);
        
        //recibir el valor
        char *valor = malloc(tamanio+1);
        recv(fd_memoria, valor, tamanio,0);
        valor[tamanio] = '\0';

        log_info(cpu_logger, "PID: <%d> - Acción: LEER - Dirección Física: <%d> - Valor: <%s>", PID, dir_fisica_read, valor); //Acá paso lo mismo cn el valor ya que se lo envía la memoria. 1ro debo convertir la dir. logica a fisica y ahí enviarselo a Memoria; y la rta sería el valor
        free(valor);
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
