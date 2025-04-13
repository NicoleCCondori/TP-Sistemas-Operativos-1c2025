#ifndef UTILS_SHARED_H_
#define UTILS_SHARED_H_

#include <stdlib.h>
#include <stdio.h>

#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <commons/log.h>
#include <commons/collections/list.h>

/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
//void saludar(char* quien);

//////////////SYSCALLS////////////////
typedef enum {
    PROCESS_CREATE,
    PROCESS_EXIT,
    THREAD_CREATE,
    THREAD_JOIN,
    THREAD_CANCEL,
    THREAD_EXIT,
    MUTEX_CREATE,
    MUTEX_LOCK,
    MUTEX_UNLOCK,
    IO,
    DUMP_MEMORY
} SyscallType;












/*typedef struct {
    SyscallType type;
    int pid;       // Identificador del proceso
    char* filename; // Nombre del archivo de pseudocódigo (si aplica)
    int size;      // Tamaño del proceso (si aplica)
    int priority;  // Prioridad del hilo (si aplica)
} SyscallProcess;*/
typedef enum{
    NEW,
    READY,
    EXEC,
    BLOCKED,
    EXIT,
    //READYPLUS,
} estado;

typedef struct{
	int pid;	//identificador del proceso
	size_t thread_count;	//contador de hilos
	t_list* tids; //lista de hilos asociados
    estado estado_pcb;
	pthread_mutex_t* mutexes;	//array de mutex para el proceso
	size_t mutex_count;		//contador de mutexes creado
}t_pcb;

typedef struct {
	int tid;	//IDENTIFICADOR DE HILO
	int prioridad; 		//prioriodad del hilo	
	estado estado_tcb; 
}t_tcb;



typedef struct {
    int fd_conexion;      // Descriptor de archivo para la conexión
    t_log* logger;        // Logger para registrar mensajes
} conexion_info;

typedef enum
{
	HANDSHAKE,
	MENSAJE,
	PAQUETE         // AGREGAR MAS MENSAJES QUE SEAN NECESARIOS
}op_code;

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;




int crear_conexion(char *ip, char* puerto, t_log* logger);
int iniciar_servidor(char* puerto, t_log* logger, char* mensaje_serv);
int esperar_cliente(int socket_servidor, t_log* logger, char* mensaje);
// int recibir_operacion(int socket_cliente);

void gestionar_handshake_como_cliente(int fd_conexion, const char* modulo_destino, t_log* logger);
void enviar_handshake(int conexion);
op_code recibir_operacion(int socket_cliente);
void gestionar_handshake_como_server(int conexion, t_log* logger, const char* modulo_destino);

void enviar_mensaje_string(char* mensaje, int socket_cliente);
char* recibir_mensaje_string(int socket_cliente);

#endif
