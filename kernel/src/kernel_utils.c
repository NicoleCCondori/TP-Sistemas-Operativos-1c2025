#include "kernel_utils.h"

void *recibir_conexiones_cpu_interrupt()
{
    int server_fd = 0;
    int client_fd = 0;

    // Memoria como sv
    server_fd = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_INTERRUPT);
    while ((client_fd = esperar_cliente(kernel_logger, server_fd)) != -1)
    {

        int *client_connection = malloc(sizeof(client_fd));
        *client_connection = client_fd;

        switch (recv_handshake(kernel_logger, *client_connection))
        {
        case CPU:
            log_trace(kernel_logger, "Se conectó una cpu-INTERRUPT");

            // Recibir identificador de CPU
            uint32_t id;
            // recv(client_fd, &id, SIZEOF_UINT8, MSG_WAITALL);
            //  Buscar la CPU en la lista
            // t_CPU *cpu_aux = get_cpu(id); // HACER EL MUTEX, NO DEJAR ASÍ
            //  Queda guardado el fd de interrupt en la estructura de la cpu para ser usado luego.
            // cpu_aux->interrupt_fd = client_connection;
        }
    }
}

void *recibir_conexiones_cpu_dispatch()
{
    int server_fd = 0;
    int client_fd = 0;

    // Memoria como sv
    server_fd = iniciar_servidor(kernel_logger, PUERTO_ESCUCHA_DISPATCH);
    while ((client_fd = esperar_cliente(kernel_logger, server_fd)) != -1)
    {
        int *client_connection = malloc(sizeof(client_fd));
        *client_connection = client_fd;

        switch (recv_handshake(kernel_logger, *client_connection))
        {
        case CPU:
            log_trace(kernel_logger, "Se conectó una cpu-dispatch");

            uint32_t id;
            recv(client_fd, &id, SIZEOF_UINT8, MSG_WAITALL); // Espera a recibir el id de la CPU
            t_CPU *new_cpu = malloc(sizeof(t_CPU));
            new_cpu->ID = id;
            new_cpu->dispatch_fd = client_connection;
            new_cpu->pid_actual = -1; // La CPU se marca como disponible.
            log_debug(kernel_logger, "CPU RECIBIDA CON ID <%d>", id);
            // agregar cpu a la lista de cpus disponibles
            // AGREGAR MUTEX!!!!!! ¿¿Hace falta??
            list_add(cpu_list, new_cpu);
            sem_post(&signal_cpu_available);

            // AGREGAR SEMÁFORO INDICANDO QUE HAY CPUS DISPONIBLES

            // Abriendo hilo para atender la CPU entrante
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_cpu, client_connection);
            pthread_detach(hilo_cpu);
        }
    }
}

void *atender_cpu(void *arg)
{
    int *socket_connection = (int *)arg;
    uint8_t op_code;
    while (1)
    {
        recv(*socket_connection, &(op_code), SIZEOF_UINT8, MSG_WAITALL); // Esperamos
                                                                         // Lo que la CPU devuelva
        // Procesar el motivo: IO, EXIT, etc. -> hacerlo con un switch
    }

    close(*socket_connection);
    free(socket_connection);
    return NULL;
}

t_PCB *init_process(char *path, int size)
{
    t_PCB *new_pcb = malloc(sizeof(t_PCB));
    new_pcb->file_path = path;
    new_pcb->size = size;
    new_pcb->PID = rand();

    for (int i = 0; i < CANT_ESTADOS; i++)
    {
        new_pcb->ME[i] = 0;
        new_pcb->MT[i] = temporal_create();
        temporal_stop(new_pcb->MT[i]);
    }

    return new_pcb;
}

t_CPU *get_cpu(int PID)
{
    bool cpu_contains(void *ptr)
    {
        t_CPU *aux_cpu = (t_CPU *)ptr;
        return (aux_cpu->ID == PID);
    }

    // pthread_mutex_lock(&mutex_process_list);
    t_CPU *aux_cpu = list_find(cpu_list, cpu_contains);
    // pthread_mutex_unlock(&mutex_process_list);

    return aux_cpu;
}

void init_pcb_memory(t_PCB *new_pcb)
{
    int socket_cliente = 0;
    if ((socket_cliente = connect_to_memory()) < -1)
    {
        log_error(kernel_logger, "Fallo al conectar el kernel con memoria al crear proceso");
        abort();
    }
    char *file_path = new_pcb->file_path;
    log_debug(kernel_logger, "EL SOCKET CON MEMORIA ES: <%d>", socket_cliente);
    t_paquete *paquete_send = crear_paquete(OP_INIT_PROC);
    t_buffer *buffer_send = buffer_create(SIZEOF_UINT32 * 3 + strlen(file_path) + 1);
    buffer_add_uint32(buffer_send, (uint32_t)new_pcb->PID);
    buffer_add_uint32(buffer_send, (uint32_t)new_pcb->size);
    buffer_add_string(buffer_send, file_path);
    buffer_send->offset = 0;

    paquete_send->buffer = buffer_send;
    enviar_paquete(paquete_send, socket_cliente);
    eliminar_paquete(paquete_send);

    // Se espera la respuesta positiva de memoria para poder mandarlo a la cola de READY.
    int res = 0;
    recv(socket_cliente, &res, SIZEOF_UINT32, MSG_WAITALL);

    // Acá va a haber que usar MUTEX para las COLAS.
    if (res == SUCCESS)
    {
        temporal_stop(new_pcb->MT[NEW]);
        // Enviar el proceso a la cola READY.
        pthread_mutex_lock(&mutex_ready_list);
        list_add(ready_list, new_pcb);
        temporal_resume(new_pcb->MT[READY]);
        pthread_mutex_unlock(&mutex_ready_list);
        // Log obligatorio
        log_info(kernel_logger, "## (<%d>) Pasa del estado <NEW> al estado <READY>", new_pcb->PID);
        sem_post(&signal_ready);
    }
    else
    {
        // Se manda a la cola NEW para esperar a ser inicializado nuevamente.
        // No pongo mutex porque el algoritmo de largo plazo ya los hizo.
        list_add_in_index(new_list, 0, new_pcb);
        log_trace(kernel_logger, "Proceso no pudo ser creado y se lo envió a la cola NEW");
    }
    close(socket_cliente);
}