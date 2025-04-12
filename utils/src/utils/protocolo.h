#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_

#include <commons/log.h>
#include <sys/socket.h>

#define SIZEOF_UINT64 sizeof(uint64_t)
#define SIZEOF_UINT32 sizeof(uint32_t)
#define SIZEOF_UINT16 sizeof(uint16_t)
#define SIZEOF_UINT8 sizeof(uint8_t)

typedef enum
{
    SUCCESS,
    FAILURE
} result;

typedef enum
{
    KERNEL,
    CPU,
    MEMORIA,
    IO_MODULO
} op_module;

typedef enum
{
    // ──────────────── CPU → Kernel ────────────────
    OP_DUMP_MEMORY = 0,
    OP_INIT_PROC,
    OP_IO,
    OP_EXIT,

    // ──────────────── CPU ↔ Memoria ────────────────
    OP_GET_INSTRUCTION,
    OP_READ_MEM,
    OP_WRITE_MEM,
    OP_NOOP,
    OP_GOTO,
    OP_GET_EXECUTION_CONTEXT,
    OP_UPDATE_CONTEXT,

    // ──────────────── Kernel → Memoria ────────────────
    OP_FINALIZAR_PROC,
    OP_SUSPENDER_PROC,

    // ──────────────── IO → Kernel ────────────────
    OP_IO_COMPLETADA,

    // ──────────────── CPU → Kernel ────────────────
    OP_DEVOLVER_PROCESO,

    // ──────────────── Kernel → CPU ────────────────
    OP_ENVIAR_PROCESO,
    OP_INTERRUPCION
} op_codigo_t;

typedef struct
{
    uint32_t PID;
    uint32_t size;
    t_list *TIDs;
    t_list *mutex; // Lo dejo comentado para cuando lo necesitemos.
    t_list *instructions;
    char *file_path;
} *t_PCB;

typedef struct
{
    uint32_t size;   // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void *stream;    // Payload
} t_buffer;

typedef struct
{
    uint8_t op_code;
    t_buffer *buffer;
} t_paquete;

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