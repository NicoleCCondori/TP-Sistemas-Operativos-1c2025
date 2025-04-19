#include "utils/protocolo.h"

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
    int32_t module;
    size_t response;

    int32_t handshake;
    int32_t resultOk = 1;
    int32_t resultError = -1;

    recv(server_fd, &module, sizeof(int32_t), MSG_WAITALL);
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
// -----------          TODO LO QUE SEA BUFFER VA ACÁ           -----------
void crear_buffer(t_paquete *paquete)
{
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = 0;
    paquete->buffer->offset = 0;
    paquete->buffer->stream = NULL;
}

t_buffer *buffer_create(uint32_t size)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));
    buffer->size = size;
    buffer->offset = 0;
    buffer->stream = malloc(size);
    return buffer;
};

void enviar_buffer(t_buffer *buffer, int socket_cliente)
{
    // serializar buffer:::
    void *magic = malloc(sizeof(uint32_t) * 2 + buffer->size);
    int desplazamiento = 0;

    memcpy(magic + desplazamiento, &buffer->size, SIZEOF_UINT32);
    desplazamiento += SIZEOF_UINT32;
    memcpy(magic + desplazamiento, &(buffer->offset), SIZEOF_UINT32);
    desplazamiento += SIZEOF_UINT32;
    memcpy(magic + desplazamiento, buffer->stream, buffer->size);

    send(socket_cliente, magic, buffer->size + sizeof(uint32_t) * 2, 0);

    free(magic);
}

void buffer_recv(int socket_connection, t_buffer *buffer_recv)
{
    buffer_recv->size = 0;
    buffer_recv->offset = 0;
    buffer_recv->stream = NULL;
    recv(socket_connection, &buffer_recv->size, SIZEOF_UINT32, 0);
    recv(socket_connection, &buffer_recv->offset, SIZEOF_UINT32, 0);
    buffer_recv->stream = malloc(buffer_recv->size);
    recv(socket_connection, buffer_recv->stream, buffer_recv->size, 0);
}

t_buffer *recibir_buffer(int unSocket) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    if (buffer == NULL) {
        perror("Error al asignar memoria para t_buffer");
        return NULL;
    }

    if (recv(unSocket, &(buffer->size), sizeof(int), MSG_WAITALL) <= 0) {
        perror("Error al recibir el tamaño del buffer");
        free(buffer);
        return NULL;
    }

    buffer->stream = malloc(buffer->size);
    if (buffer->stream == NULL) {
        perror("Error al asignar memoria para el stream del buffer");
        free(buffer);
        return NULL;
    }

    if (recv(unSocket, buffer->stream, buffer->size, MSG_WAITALL) <= 0) {
        perror("Error al recibir el stream del buffer");
        free(buffer->stream);
        free(buffer);
        return NULL;
    }

    return buffer;
}

void buffer_destroy(t_buffer *buffer)
{
    free(buffer->stream);
    free(buffer);
}

// Agrega un stream al buffer en la posición actual y avanza el offset
void buffer_add(t_buffer *buffer, void *data, uint32_t size)
{
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
};

// Agrega un uint32_t al buffer
void buffer_add_uint32(t_buffer *buffer, uint32_t data)
{
    buffer_add(buffer, &data, sizeof(uint32_t));
}

// Agrega un uint8_t al buffer
void buffer_add_uint8(t_buffer *buffer, uint8_t data)
{
    buffer_add(buffer, &data, sizeof(uint8_t));
}

// Agrega string al buffer con un uint32_t adelante indicando su longitud
void buffer_add_string(t_buffer *buffer, char *string)
{
    uint32_t str_length = strlen(string) + 1;
    // Primero se agrega la cantidad de bytes.
    buffer_add_uint32(buffer, str_length);
    // Ahora, el string.
    buffer_add(buffer, string, str_length);
}

// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void buffer_read(t_buffer *buffer, void *data, uint32_t size)
{
    memcpy(data, buffer->stream + buffer->offset, size);
    buffer->offset += size;
};

// Lee un uint32_t del buffer y avanza el offset
uint32_t buffer_read_uint32(t_buffer *buffer)
{
    uint32_t data;
    buffer_read(buffer, &data, sizeof(uint32_t));
    return data;
}
// Lee un uint8_t del buffer y avanza el offset
uint8_t buffer_read_uint8(t_buffer *buffer)
{
    uint8_t data;
    buffer_read(buffer, &data, sizeof(uint8_t));
    return data;
}

// Lee un string y su longitud del buffer y avanza el offset
char *buffer_read_string(t_buffer *buffer, uint32_t *length)
{
    *length = buffer_read_uint32(buffer);
    char *string = malloc(*length);
    buffer_read(buffer, string, *length);
    return string;
}

void eliminar_paquete(t_paquete *paquete)
{
    if (paquete->buffer->stream != NULL)
    {
        free(paquete->buffer->stream);
    }
    if (paquete->buffer != NULL)
    {
        free(paquete->buffer);
    }
    if (paquete != NULL)
    {
        free(paquete);
    }
}

////////////////////SERIALIZACION///////////////////////////////

void enviar_mensaje_string(char *mensaje, int socket_cliente)
{
    int tamanio = strlen(mensaje) + 1;
    void *a_enviar = malloc(tamanio + sizeof(int));
    memcpy(a_enviar, &tamanio, sizeof(int));
    memcpy(a_enviar + sizeof(int), mensaje, tamanio);
    send(socket_cliente, a_enviar, tamanio + sizeof(int), 0);
    free(a_enviar);
}

////////////////////DESERIALIZACION////////////////////////////

char *recibir_mensaje_string(int socket_cliente)
{
    int tamanio;
    recv(socket_cliente, &tamanio, sizeof(int), MSG_WAITALL);
    char *mensaje = malloc(tamanio);
    recv(socket_cliente, mensaje, tamanio, MSG_WAITALL);

    return mensaje;
}

