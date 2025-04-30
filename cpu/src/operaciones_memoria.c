#include "operaciones_memoria.h"

void get_context(uint32_t PID, uint32_t *PC, int socket_connection)
{
    t_paquete *paquete_send = crear_paquete(OP_GET_EXECUTION_CONTEXT);
    t_buffer *buffer = buffer_create(SIZEOF_UINT32);
    buffer_add_uint32(buffer, PID);
    buffer->offset = 0;
    paquete_send->buffer = buffer;

    enviar_paquete(paquete_send, socket_connection);
    eliminar_paquete(paquete_send);
/*     uint8_t inst = OP_GET_EXECUTION_CONTEXT;
    send(socket_connection, &inst, SIZEOF_UINT8,0);
    uint8_t pid = PID;
    send(socket_connection, &pid, SIZEOF_UINT8,0); */
    // Se recibe el contexto de ejecución.
    recv(socket_connection, PC, SIZEOF_UINT32, 0);
}

char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC)
{
    // Enviar a memoria
    //  Serializar PID y PC
    t_paquete *paquete_send_inst = crear_paquete(OP_GET_INSTRUCTION);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    enviar_paquete(paquete_send_inst, socket_cliente);
    eliminar_paquete(paquete_send_inst);

    // esperar los datos de memoria
    t_buffer *buffer_r;
    buffer_r = malloc(sizeof(t_buffer));
    buffer_recv(socket_cliente, buffer_r);
    // Se recibe el contexto de ejecución.
    uint32_t str_size;
    char *inst = buffer_read_string(buffer_r, &str_size);

    buffer_destroy(buffer_r);
    return inst;
}

char *fetch(int fd_, int PID, uint32_t *PC)
{
    get_context(PID, PC, fd_);
    log_info(cpu_logger, "## PID: <%d> - FETCH - Program Counter: <%d>", PID, *PC);
    return recv_instruction(fd_, PID, *PC);
}

void update_context(int fd_, uint32_t PID, uint32_t PC){
    t_paquete *paquete_send_inst = crear_paquete(OP_UPDATE_CONTEXT);
    t_buffer *buffer_send_inst = buffer_create(SIZEOF_UINT32 * 2);
    buffer_add_uint32(buffer_send_inst, PID);
    buffer_add_uint32(buffer_send_inst, PC);
    buffer_send_inst->offset = 0;
    paquete_send_inst->buffer = buffer_send_inst;
    enviar_paquete(paquete_send_inst, fd_);
    eliminar_paquete(paquete_send_inst);
}
