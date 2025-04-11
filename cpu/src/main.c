#include <utils/hello.h>
#include <utils/protocolo.h>
int main(int argc, char* argv[]) {
    saludar("cpu");
    send_handshake(log,fd_memoria,"CPU/MEMORIA", CPU);
    return 0;
}
