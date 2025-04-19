#include <cpu_escucha_memoria.h>

void *cpu_escucha_memoria(void* args){ 
    log_info(cpu_logger, "Ingresamos a memoria");
    int *fd_ = (int *)args;
    free(args);
    
    while(1){

    }
}

/*char* fetch(int fd_,int pid, int pc){
    return recv_instruction(fd_, pid, pc);
}*/


/*char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC)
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
}*/