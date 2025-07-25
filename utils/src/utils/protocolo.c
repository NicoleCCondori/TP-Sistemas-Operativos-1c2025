#include "utils/protocolo.h"

bool send_handshake(t_log *logger, int fd_connection, const char *connection_name, int module)
{
    size_t bytes;
    int32_t result = 0;
    bytes = send(fd_connection, &module, sizeof(int32_t), 0);
    //log_info(logger, "modulo enviado: %d", module);
    bytes = recv(fd_connection, &result, sizeof(int32_t), MSG_WAITALL);
    //log_info(logger, "resultado recibido: %d", result);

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
    //log_info(log, "modulo recibido: %d", module);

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

t_buffer *buffer_create(uint32_t size)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));
    buffer->size = size;
    buffer->offset = 0;
    buffer->stream = malloc(size);
    return buffer;
};

void crear_buffer(t_paquete *paquete)
{
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = 0;
    paquete->buffer->offset = 0;
    paquete->buffer->stream = NULL;
}

void eliminar_buffer(t_buffer *buffer)
{
    if (buffer->stream != NULL)
        free(buffer->stream);
    if (buffer != NULL)
        free(buffer);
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
    recv(socket_connection, &buffer_recv->size, SIZEOF_UINT32, MSG_WAITALL);
    recv(socket_connection, &buffer_recv->offset, SIZEOF_UINT32, MSG_WAITALL);
    buffer_recv->stream = malloc(buffer_recv->size);
    recv(socket_connection, buffer_recv->stream, buffer_recv->size, MSG_WAITALL);
}

t_buffer *recibir_buffer(int unSocket)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));
    if (buffer == NULL)
    {
        perror("Error al asignar memoria para t_buffer");
        return NULL;
    }

    if (recv(unSocket, &(buffer->size), sizeof(int), MSG_WAITALL) <= 0)
    {
        perror("Error al recibir el tamaño del buffer");
        free(buffer);
        return NULL;
    }

    buffer->stream = malloc(buffer->size);
    if (buffer->stream == NULL)
    {
        perror("Error al asignar memoria para el stream del buffer");
        free(buffer);
        return NULL;
    }

    if (recv(unSocket, buffer->stream, buffer->size, MSG_WAITALL) <= 0)
    {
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

//---------PAQUETE

void *serializar_paquete(t_paquete *paquete, int bytes)
{
    void *magic = malloc(bytes);
    int desplazamiento = 0;

    memcpy(magic + desplazamiento, &(paquete->op_code), sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);
    memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
    desplazamiento += paquete->buffer->size;

    return magic;
}

t_paquete *crear_paquete(int codigo) // CREA BUFFER
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->op_code = (uint8_t)codigo;
    crear_buffer(paquete); // Le inyecta un buffer
    return paquete;
}

t_paquete *recibir_paquete(int unSocket)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (paquete == NULL)
    {
        perror("Error al asignar memoria para t_paquete");
        return NULL;
    }

    paquete->buffer = recibir_buffer(unSocket);
    if (paquete->buffer == NULL)
    {
        free(paquete);
        return NULL;
    }

    paquete->buffer->offset = 0;
    return paquete;
}

void enviar_paquete(t_paquete *paquete, int socket_cliente)
{
    // int bytes = paquete->buffer->size + 2 * sizeof(int);
    int bytes = paquete->buffer->size + sizeof(uint8_t) + sizeof(uint32_t);

    void *a_enviar = serializar_paquete(paquete, bytes);

    int bytes_enviados = send(socket_cliente, a_enviar, bytes, 0);

    if (bytes_enviados < 0)
    {
        close(socket_cliente);
        printf("El cliente cerró la conexión.\n");
    }
    free(a_enviar);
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

void agregar_int_a_paquete(t_paquete *paquete, int valor)
{
    paquete->buffer->size += sizeof(int);
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size); // Agranda el tamanio del stream
    memcpy(paquete->buffer->stream + paquete->buffer->offset, &valor, sizeof(int));
    paquete->buffer->offset += sizeof(int);
}
void agregar_uint8_a_paquete(t_paquete *paquete, uint8_t valor)
{
    paquete->buffer->size += sizeof(uint8_t);
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size); // Agranda el tamanio del stream
    memcpy(paquete->buffer->stream + paquete->buffer->offset, &valor, sizeof(uint8_t));
    paquete->buffer->offset += sizeof(uint8_t);
}
void agregar_uint32_a_paquete(t_paquete *paquete, uint32_t valor)
{
    paquete->buffer->size += sizeof(uint32_t);
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size); // Agranda el tamanio del stream
    memcpy(paquete->buffer->stream + paquete->buffer->offset, &valor, sizeof(uint32_t));
    paquete->buffer->offset += sizeof(uint32_t);
}
void agregar_string_a_paquete(t_paquete *paquete, char *string)
{
    int tamanio_string = strlen(string) + 1;
    paquete->buffer->size += sizeof(int);
    paquete->buffer->size += sizeof(char) * tamanio_string;
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size);

    memcpy(paquete->buffer->stream + paquete->buffer->offset, &tamanio_string, sizeof(int));
    memcpy(paquete->buffer->stream + paquete->buffer->offset + sizeof(int), string, sizeof(char) * tamanio_string);
    paquete->buffer->offset += sizeof(int);
    paquete->buffer->offset += sizeof(char) * tamanio_string;
}

void agregar_void_a_paquete(t_paquete *paquete, void *bytes_agregar, int cant_bytes)
{

    paquete->buffer->size += cant_bytes;
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size);
    memcpy(paquete->buffer->stream + paquete->buffer->offset, bytes_agregar, cant_bytes);
    paquete->buffer->offset += cant_bytes;
}

////////////////////SERIALIZACION///////////////////////////////

void enviar_mensaje(void *mensaje, int socket_cliente)
{
    int tamanio = sizeof(mensaje);
    void *a_enviar = malloc(tamanio);
    memcpy(a_enviar, mensaje, tamanio);
    send(socket_cliente, a_enviar, tamanio, 0);
    free(a_enviar);
}

void enviar_bool_mensaje(bool mensaje, int socket_cliente)
{
    int tamanio = sizeof(bool);
    void *a_enviar = malloc(tamanio);
    memcpy(a_enviar, &mensaje, tamanio);
    send(socket_cliente, a_enviar, tamanio, 0);
    free(a_enviar);
}

void enviar_int_mensaje(int mensaje, int socket_cliente)
{
    int tamanio = sizeof(int);
    void *a_enviar = malloc(tamanio);
    memcpy(a_enviar, &mensaje, tamanio);
    send(socket_cliente, a_enviar, tamanio, 0);
    free(a_enviar);
}

void enviar_mensaje_string(char *mensaje, int socket_cliente)
{
    int tamanio = strlen(mensaje) + 1;
    void *a_enviar = malloc(tamanio + sizeof(int));
    memcpy(a_enviar, &tamanio, sizeof(int));
    memcpy(a_enviar + sizeof(int), mensaje, tamanio);
    send(socket_cliente, a_enviar, tamanio + sizeof(int), 0);
    free(a_enviar);
}

void enviar_opcode(op_codigo_t op_code_a_enviar, int socket_cliente)
{
    int tamanio = sizeof(op_codigo_t);
    void *a_enviar = malloc(tamanio);
    memcpy(a_enviar, &op_code_a_enviar, tamanio);
    send(socket_cliente, a_enviar, tamanio, 0);
    free(a_enviar);
}

////////////////////DESERIALIZACION////////////////////////////

void *recibir_mensaje(int socket_cliente)
{
    int tamanio_mensaje;
    recv(socket_cliente, &tamanio_mensaje, sizeof(int), MSG_WAITALL);
    void *mensaje = malloc(tamanio_mensaje);
    recv(socket_cliente, mensaje, tamanio_mensaje, MSG_WAITALL);
    return mensaje;
}

bool recibir_bool_mensaje(int socket_cliente)
{
    bool mensaje;
    recv(socket_cliente, &mensaje, sizeof(bool), MSG_WAITALL);
    return mensaje;
}

int recibir_int_mensaje(int socket_cliente)
{
    int mensaje;
    recv(socket_cliente, &mensaje, sizeof(int), MSG_WAITALL);
    return mensaje;
}

char *recibir_mensaje_string(int socket_cliente)
{
    int tamanio;
    recv(socket_cliente, &tamanio, sizeof(int), MSG_WAITALL);
    char *mensaje = malloc(tamanio);
    recv(socket_cliente, mensaje, tamanio, MSG_WAITALL);

    return mensaje;
}

op_codigo_t recibir_operacion(int socket_cliente)
{
    op_codigo_t cod_op;
    int bytesRecibidos = recv(socket_cliente, &cod_op, sizeof(op_codigo_t), MSG_WAITALL);
    if (bytesRecibidos > 0)
    {
        if (bytesRecibidos != sizeof(int))
        {
            printf("Recibidos %d bytes, esperaba %zu bytes\n", bytesRecibidos, sizeof(int));
        }
        return cod_op;
    }
    else if (bytesRecibidos == 0)
    {
        printf("El cliente cerró la conexión.\n");
        close(socket_cliente);
        return -1;
    }
    else
    {
        printf("Error al recibir el codigo de operacion\n");
        close(socket_cliente);
        return -2;
    }
}

int leer_int_del_buffer(t_buffer *buffer)
{
    int valor;
    int tamanio = sizeof(int);
    memcpy(&valor, buffer->stream + buffer->offset, tamanio);
    buffer->offset += tamanio;
    return valor;
}
uint8_t leer_uint_8_del_buffer(t_buffer *buffer)
{
    int valor;
    int tamanio = sizeof(uint8_t);
    memcpy(&valor, buffer->stream + buffer->offset, tamanio);
    buffer->offset += tamanio;
    return valor;
}
uint32_t leer_uint_32_del_buffer(t_buffer *buffer)
{
    int valor;
    int tamanio = sizeof(uint32_t);
    memcpy(&valor, buffer->stream + buffer->offset, tamanio);
    buffer->offset += tamanio;
    return valor;
}

char *leer_string_del_buffer(t_buffer *buffer)
{
    int tamanio_string;
    tamanio_string = leer_int_del_buffer(buffer);

    char *string = malloc(tamanio_string);

    memcpy(string, buffer->stream + buffer->offset, tamanio_string);
    buffer->offset += (strlen(string) + 1); // tamanio_string;

    return string;
}

void *leer_void_del_buffer(t_buffer *buffer, int tamanio)
{
    void *bytes_leidos = malloc(tamanio);

    memcpy(bytes_leidos, buffer->stream + buffer->offset, tamanio);
    buffer->offset += (tamanio); // tamanio_void;

    return bytes_leidos;
}
