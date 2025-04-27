#ifndef CPU_ESCUCHA_K_DISPATCH_H_
#define CPU_ESCUCHA_K_DISPATCH_H_

#include "cpu_utils.h"

void cpu_escucha_kernel_dispatch(void *);
char *fetch(int fd_, int pid, int pc);
char *recv_instruction(int socket_cliente, uint32_t PID, uint32_t PC);
void decode_execute(char *instruccion, uint32_t PID, uint32_t PC,int fd);
t_dictionary *dict_protocol();
void send_syscall(op_codigo_t opcode, int param_count, int client_dispatch_fd, ...);
#endif