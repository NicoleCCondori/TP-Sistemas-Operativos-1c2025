#include "iniciar_cpu.h"

//VAR GLOBALES
t_dictionary *dict;

t_log* cpu_logger;
t_config* cpu_config;

int fd_cpu_dispatch;
int fd_cpu_interrupt;
int fd_kernel_dispatch;
int fd_kernel_interrupt;
int fd_memoria;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_KERNEL_DISPATCH;
char* PUERTO_KERNEL_INTERRUPT;
int ENTRADAS_TLB;
char* REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char* REEMPLAZO_CACHE;
int RETARDO_CACHE;
char* LOG_LEVEL;

bool interrupt;

pthread_mutex_t mutex_cpu;

void iniciar_cpu(uint32_t id){
    iniciar_logger(id);
    iniciar_configs();
    //mostrar_configs();
    //dict_protocol();
    pthread_mutex_init(&mutex_cpu, NULL);
}

void iniciar_logger(uint32_t id){
    char arch_cpu_con_id[64];
    sprintf(arch_cpu_con_id, "cpu_%d.log", id);
    cpu_logger = log_create(arch_cpu_con_id, "LOGGER_CPU", true, LOG_LEVEL_INFO);
	if( cpu_logger == NULL){
		perror ("Algo raro paso con el log, nose pudo crear o encontrar el archivo");
		exit(EXIT_FAILURE);
	}
}

void iniciar_configs(){
    cpu_config = levantar_config(getcwd(NULL, 0), "cpu");
    
    IP_MEMORIA=config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA=config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_KERNEL=config_get_string_value(cpu_config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH=config_get_string_value(cpu_config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT=config_get_string_value(cpu_config, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB=config_get_int_value(cpu_config, "ENTRADAS_TLB");
    REEMPLAZO_TLB=config_get_string_value(cpu_config, "REEMPLAZO_TLB");
    ENTRADAS_CACHE=config_get_int_value(cpu_config, "ENTRADAS_CACHE");
    REEMPLAZO_CACHE=config_get_string_value(cpu_config, "REEMPLAZO_CACHE");
    RETARDO_CACHE=config_get_int_value(cpu_config, "RETARDO_CACHE");
    LOG_LEVEL=config_get_string_value(cpu_config, "LOG_LEVEL");
}

void mostrar_configs(){

    log_info(cpu_logger, "IP_MEMORIA: %s", IP_MEMORIA);
    log_info(cpu_logger, "PUERTO_MEMORIA: %s", PUERTO_MEMORIA);
    log_info(cpu_logger, "IP_KERNEL: %s", IP_KERNEL);
    log_info(cpu_logger, "PUERTO_KERNEL_DISPATCH: %s", PUERTO_KERNEL_DISPATCH);
    log_info(cpu_logger, "PUERTO_KERNEL_INTERRUPT: %s",PUERTO_KERNEL_INTERRUPT);
    log_info(cpu_logger, "ENTRADAS_TLB: %i",ENTRADAS_TLB);
    log_info(cpu_logger, "REEMPLAZO_TLB: %s",REEMPLAZO_TLB);
    log_info(cpu_logger, "ENTRADAS_CACHE: %i",ENTRADAS_CACHE);
    log_info(cpu_logger, "REEMPLAZO_CACHE: %s",REEMPLAZO_CACHE);
    log_info(cpu_logger, "RETARDO_CACHE: %i",RETARDO_CACHE);
    log_info(cpu_logger, "LOG_LEVEL: %s",LOG_LEVEL);
}

void conectar_kernel_dispatch(uint8_t id){
    //Cliente CPU a kernel_dispatch
    log_info(cpu_logger,"Intento de conexion con kernel_dispatch...");
    
    fd_kernel_dispatch = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    send_handshake(cpu_logger, fd_kernel_dispatch,"CPU -> KERNEL_DISPATCH", CPU_DISPATCH);
    //int *new_fd = malloc(sizeof(int));
    //new_fd = &fd_kernel_dispatch;
    log_info(cpu_logger, "Voy a enviar el id a kernel_dispatch...");
    //falta enviar el id
    send(fd_kernel_dispatch, &id, SIZEOF_UINT8, 0);

    //hilo para conectarse con Kernel Dispatch / atender
    pthread_t hilo_kernel_dispatch;  
    pthread_create(&hilo_kernel_dispatch, NULL, (void *)cpu_escucha_kernel_dispatch, &fd_kernel_dispatch);
    pthread_detach(hilo_kernel_dispatch);  
}

void conectar_kernel_interrupt(uint8_t id){
    //Cliente CPU a kernel_interrupt
    log_info(cpu_logger,"Intento de conexion con kernel_interrupt...");
    fd_kernel_interrupt = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    send_handshake(cpu_logger, fd_kernel_interrupt,"CPU -> KERNEL_INTERRUPT", CPU_INTERRUPT);
    
    log_info(cpu_logger, "Voy a enviar el id a kernel_Interrupt...");
    uint32_t id_send = id;
    send(fd_kernel_interrupt, &id_send, SIZEOF_UINT32, 0);
    //hilo para conectarse con Kernel Interrupt / atender
    pthread_t hilo_kernel_interrupt;
    pthread_create(&hilo_kernel_interrupt, NULL, (void*)cpu_escucha_kernel_interrupt,&fd_kernel_interrupt);
    pthread_detach(hilo_kernel_interrupt);
}

/*void dict_protocol()
{
    t_dictionary *dict = dictionary_create();

    // Peticiones de ejecución
    dictionary_put(dict, "OP_NOOP", OP_NOOP);
    dictionary_put(dict, "OP_GOTO", OP_GOTO);
    dictionary_put(dict, "OP_WRITE_MEM", OP_WRITE_MEM);
    dictionary_put(dict, "OP_READ_MEM", OP_READ_MEM);
    dictionary_put(dict, "OP_IO", OP_IO);
    dictionary_put(dict, "OP_DUMP_MEMORY", OP_DUMP_MEMORY);
    dictionary_put(dict, "OP_EXIT", OP_EXIT);
    dictionary_put(dict, "OP_INIT_PROC",OP_INIT_PROC );
}*/
