#ifndef CPU_ESCUCHA_K_DISPATCH_H_
#define CPU_ESCUCHA_K_DISPATCH_H_

#include "cpu_utils.h"

void cpu_escucha_kernel_dispatch(void *);
void decode_execute(char *instruccion, uint32_t PID, uint32_t *PC, int fd);
//void send_syscall(op_codigo_t opcode, int client_dispatch_fd, ...);
void send_init_proc_syscall(int, char*, uint32_t);
void send_io_syscall(int , uint32_t , uint32_t , const char* , uint32_t );
void send_dump_memory_syscall(int , uint32_t , uint32_t );
void send_exit_syscall(int , uint32_t , uint32_t );
void send_interrupcion_syscall(int, uint32_t , uint32_t );
#endif