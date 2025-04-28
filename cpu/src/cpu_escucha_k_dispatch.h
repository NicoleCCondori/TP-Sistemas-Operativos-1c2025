#ifndef CPU_ESCUCHA_K_DISPATCH_H_
#define CPU_ESCUCHA_K_DISPATCH_H_

#include "cpu_utils.h"

void cpu_escucha_kernel_dispatch(void *);
void decode_execute(char *instruccion, uint32_t PID, uint32_t *PC, int fd);
void send_syscall(op_codigo_t opcode, int client_dispatch_fd, ...);
#endif