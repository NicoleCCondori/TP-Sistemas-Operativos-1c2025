#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_

#include <commons/log.h>
#include <commons/error.h>
#include <commons/collections/list.h>
#include <sys/socket.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> //para error del close


#define SIZEOF_UINT64 sizeof(uint64_t)
#define SIZEOF_UINT32 sizeof(uint32_t)
#define SIZEOF_UINT16 sizeof(uint16_t)
#define SIZEOF_UINT8 sizeof(uint8_t)
#define CANT_ESTADOS 7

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

typedef enum
{
    NEW,
    READY,
    EXEC,
    BLOCKED,
    EXIT,
    SUSP_READY,
    SUSP_BLOCKED
} estado_proceso_t;

typedef struct
{
    // Sobre el proceso en sí.
    uint32_t PID;
    uint32_t size;
    uint32_t PC;
    // Sobre las instrucciones.
    t_list *instructions;
    char *file_path;
    // Sobre sus estados.
    int ME[CANT_ESTADOS]; // contabilizando la cantidad de veces que el proceso estuvo un estado
} t_PCB;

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
// FUNCIONES PARA BUFFER
/**
 * @brief Crea el buffer del paquete.
 * @param paquete puntero a paquete a crear.
 * @return devuelve el paquete inicializado.
 */
void crear_buffer(t_paquete *paquete);
/**
 * @brief Crea un baffer de tamaño /zise/.
 * @param size Tamaño del buffer a crear.
 * @return devuelve el buffer inicializado.
 */
t_buffer *buffer_create(uint32_t size);
t_buffer *recibir_buffer(int unSocket);
void buffer_destroy(t_buffer *buffer);
void enviar_buffer(t_buffer *buffer, int socket_cliente);
void buffer_add(t_buffer *buffer, void *data, uint32_t size);
void buffer_add_uint32(t_buffer *buffer, uint32_t data);
void buffer_add_string(t_buffer *buffer, char *string);
void buffer_read(t_buffer *buffer, void *data, uint32_t size);
uint32_t buffer_read_uint32(t_buffer *buffer);
uint8_t buffer_read_uint8(t_buffer *buffer);
char *buffer_read_string(t_buffer *buffer, uint32_t *length);
//---------
void eliminar_paquete(t_paquete *paquete);





//serializacion
void enviar_mensaje_string(char* mensaje, int socket_cliente);
//deserializacion
char* recibir_mensaje_string(int socket_cliente);




#endif