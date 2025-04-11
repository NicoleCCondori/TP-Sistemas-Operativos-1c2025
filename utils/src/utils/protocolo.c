#include"utils/protocolo.h"

bool send_handshake(t_log *logger, int fd_connection, const char *connection_name, int module)
{
    size_t bytes;
    int32_t result = 0;
    bytes = send(fd_connection, &module, sizeof(int), 0);
    bytes = recv(fd_connection, &result, sizeof(int32_t), MSG_WAITALL);

    if (result == 1)
    {
        log_trace(logger, "Handshake OK de %s, bienvenido", connection_name);
        return true;
    }
    else
    {
        log_error(logger, "Handshake ERROR, no te conozco");
        close(fd_connection);
        return false;
    }
}

int recv_handshake(t_log *log, int server_fd)
{
    size_t module;
    size_t response;

    int32_t handshake;
    int32_t resultOk = 1;
    int32_t resultError = -1;
    
    module = recv(server_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
    response = send(server_fd, &resultOk, sizeof(int32_t), 0);
    return module; 
    /*if (handshake == 1)
    {
        bytes = send(server_fd, &resultOk, sizeof(int32_t), 0);
        log_trace(log, "Buenas tardes, caballero.");
    }
    else
    {
        bytes = send(server_fd, &resultError, sizeof(int32_t), 0);
        log_trace(log, "Che, se quiso meter un desconocido.");
    }
    return true;*/
    
}