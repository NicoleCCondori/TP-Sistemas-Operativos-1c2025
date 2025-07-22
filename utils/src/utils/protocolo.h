#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_

#include <commons/log.h>
#include <commons/error.h>
#include <commons/temporal.h>
#include <commons/collections/list.h>
#include <sys/socket.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> //para error del close
#include <pthread.h>
#include <math.h>
#include <semaphore.h>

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
    CPU_INTERRUPT,
    CPU_DISPATCH,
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
    OP_RESPUESTA_INTERRUPCION,
    UPDATE_PC,
    // ──────────────── CPU ↔ Memoria ────────────────
    OP_GET_INSTRUCTION,
    OP_READ_MEM,
    OP_WRITE_MEM,
    OP_NOOP,
    OP_GOTO,
    OP_GET_EXECUTION_CONTEXT,
    OP_UPDATE_CONTEXT,
    OP_MARCO,
    OP_PEDIR_PAGINA_COMPLETA,
    OP_WRITE_MEM_PAGE,

    // ──────────────── Kernel → Memoria ────────────────
    OP_FINALIZAR_PROC,
    OP_SUSPENDER_PROC,
    OP_DESUSPENDER_PROC,

    // ──────────────── IO → Kernel ────────────────
    OP_IO_COMPLETADA,
    // ──────────────── KERNEL → IO ────────────────
    OP_PETICION_IO,
    // ──────────────── CPU → Kernel ────────────────
    OP_DEVOLVER_PROCESO,

    // ──────────────── Kernel → CPU ────────────────
    OP_ENVIAR_PROCESO,
    OP_INTERRUPCION,
    // ──────────────── OTROS ────────────────
	HANDSHAKE,
    MENSAJE,
	PAQUETE,
} op_codigo_t;

typedef enum{
    PMCP,
    FIFO,
    SJF,
    SRT,
    LRU,
    CLOCK,
    CLOCK_M
} op_algorythm;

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

// Estructuras
typedef struct
{
    int ID;
    int *dispatch_fd;
    int *interrupt_fd;
    int pid_actual; // Si está ejecutando un proceso o está libre (-1)
    bool interrupt;
    sem_t interrupt_done;
    int pid_siguiente;
} t_CPU;

typedef struct
{
    uint32_t pagina;
    uint32_t marco;
    uint32_t pid;
    uint32_t contadorLRU;
} t_TLB;

typedef struct
{
    uint32_t nro_pagina;
    char* contenido;
    uint32_t pid;
    bool bit_uso; //para ambos algoritmos
    bool bit_modificado; // solo para el alg modificado
    uint32_t marco_asociado;
} t_CACHE_PAG;

typedef struct{
    bool presente;
    int marco;
    bool en_swap;
    int nro_pagina; //ver si es util
} entrada_pagina_t;

typedef struct{
    void ** entradas; //apunta a otras tablas o a las entrada(ultimo nivel)
    int nivel;
} tabla_nivel_t;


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
    estado_proceso_t status;
    pthread_mutex_t process_mutex;
    int ME[CANT_ESTADOS]; // contabilizando la cantidad de veces que el proceso estuvo un estado
    t_temporal *MT[CANT_ESTADOS];
    // Para estimar
    uint32_t prior_estimation;
    t_temporal *exec_time;
    int64_t last_exec_time;
    // Sobre la CPU que lo está ejecutando
    t_CPU exec_info;

    int io_fd;
    //Indica el tiempo que hara uso de una io
    uint32_t tiempo_bloqueado;
    pthread_t IO_counting_thread;
    bool en_blocked;    //para prueba
    //memoria
    int cant_pag;
    tabla_nivel_t* tabla_raiz;  //puntero a la tabla inicial
    //metricas memoria
    int acceso_tabla;
    int instrucciones_solicitadas;
    int bajadas_swap;
    int subidas_memoria;
    int lecturas;
    int escrituras;
    bool valido;    //indica que esta cargado en memoria principal

    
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

//---------BUFFER
t_buffer *buffer_create(uint32_t size);
void crear_buffer(t_paquete *paquete);
void buffer_recv(int socket_connection, t_buffer *buffer_recv);
void eliminar_buffer(t_buffer *buffer);
void buffer_destroy(t_buffer *buffer);
void enviar_buffer(t_buffer *buffer, int socket_cliente);
void buffer_add(t_buffer *buffer, void *data, uint32_t size);
void buffer_add_uint32(t_buffer *buffer, uint32_t data);
void buffer_add_uint8(t_buffer *buffer, uint8_t data);
void buffer_add_string(t_buffer *buffer, char *string);
void buffer_read(t_buffer *buffer, void *data, uint32_t size);
uint32_t buffer_read_uint32(t_buffer *buffer);
uint8_t buffer_read_uint8(t_buffer *buffer);
char *buffer_read_string(t_buffer *buffer, uint32_t *length);

void enviar_mensaje(void* mensaje, int socket_cliente);
void enviar_bool_mensaje(bool mensaje, int socket_cliente);
void enviar_int_mensaje(int mensaje, int socket_cliente);
void enviar_mensaje_string(char* mensaje, int socket_cliente);
void enviar_opcode(op_codigo_t op_code_a_enviar, int socket_cliente);

//---------PAQUETES
t_paquete *crear_paquete(int codigo);
void *serializar_paquete(t_paquete* paquete, int bytes);
void enviar_paquete(t_paquete *paquete, int socket_cliente);
void eliminar_paquete(t_paquete *paquete);
void agregar_int_a_paquete(t_paquete* paquete, int valor);
void agregar_uint8_a_paquete(t_paquete* paquete, uint8_t valor);
void agregar_uint32_a_paquete(t_paquete* paquete, uint32_t valor);
void agregar_string_a_paquete(t_paquete* paquete, char* valor);
void agregar_void_a_paquete(t_paquete* paquete, void* bytes_agregar,int cant_bytes);




//serializacion
void enviar_mensaje_string(char* mensaje, int socket_cliente);
//deserializacion
void* recibir_mensaje(int socket_cliente);
bool recibir_bool_mensaje(int socket_cliente);
int recibir_int_mensaje(int socket_cliente);
char* recibir_mensaje_string(int socket_cliente);
op_codigo_t recibir_operacion(int);
t_buffer* recibir_buffer(int unSocket);
t_paquete* recibir_paquete(int unSocket);
int leer_int_del_buffer(t_buffer* buffer);
uint8_t leer_uint_8_del_buffer(t_buffer* buffer);
uint32_t leer_uint_32_del_buffer(t_buffer* buffer);
char* leer_string_del_buffer(t_buffer* buffer);
void* leer_void_del_buffer(t_buffer* buffer,int tamanio);




#endif