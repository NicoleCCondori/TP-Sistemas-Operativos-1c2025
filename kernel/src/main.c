#include <utils/hello.h>
#include<utils/protocolo.h>
#include <utils/server.h>
#include <commons/log.h>

int main(int argc, char* argv[]) {
    saludar("kernel");
    t_log *log;
    int fd_memoria = crear_conexion("r","p");
    
    send_handshake(log,fd_memoria,"KERNEL/MEMORIA",KERNEL);
    return 0;
}
