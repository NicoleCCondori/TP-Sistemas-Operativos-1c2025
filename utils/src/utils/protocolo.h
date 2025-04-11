#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_

#include<commons/log.h>
#include<sys/socket.h>

#define SIZEOF_UINT64 sizeof(uint64_t)
#define SIZEOF_UINT32 sizeof(uint32_t)
#define SIZEOF_UINT16 sizeof(uint16_t)
#define SIZEOF_UINT8 sizeof(uint8_t)

typedef enum
{
    KERNEL,
    CPU,
    MEMORIA,
    IO_MODULO
} op_module;

typedef enum
{
    DUMP_MEMORY,
    INIT_PROC,
    IO,
    EXIT
} op_syscall;

typedef enum{
    GET_EXECUTION_CONTEXT,
    UPDATE_CONTEXT,
    GET_INSTRUCTION,
    READ_MEM,
    WRITE_MEM,
    NOOP,
    GOTO
} op_cpu_memoria;

typedef enum{
    FINALIZAR_PROC,
    SUSPENDER_PROC
} op_kernel_memoria;


/**
 * @brief Intenta entrar en contacto con un servidor.
 * @param logger loger.
 * @param fd Socket de conexión del cliente.
 * @param connection_name Modulos que establecen su conexión ej: Kernel/Memoria.
 * @param module constante enum del propio cliente para que el servidor identifique.
 * @return false si no se aceptó, true si se aceptó la conexión.
 */
bool send_handshake(t_log *logger, int fd, const char *connection_name, int module);
int recv_handshake(t_log *logger, int server_fd);
#endif