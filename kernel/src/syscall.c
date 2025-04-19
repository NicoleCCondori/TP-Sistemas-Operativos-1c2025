/*#include "syscall.h"

//////////////////////////////////////IO///////////////////////////////////////////////////////////

// nota: definir estructura pcb(minimo debe tener pid, pc, me, mt)

void atender_syscall_io(char *nombre_io, uint32_t tiempo_bloqueo, t_PCB *proceso)
{
    t_paquete *paquete = crear_paquete(OP_PETICION_IO);
    agregar_uint32_a_paquete(paquete, proceso->PID);
    agregar_uint32_a_paquete(paquete, tiempo_bloqueo);
    int direccion_io =  buscar_dispositivo_io(nombre_io);

    log_info(kernel_logger, "Proceso %d solicita IO '%s' por %d ms.", proceso->pid, nombre_io, tiempo_bloqueo);
    enviar_paquete(paquete, fd_io);

    queue_push(io->cola_bloqueados, proceso);
    cambiar_estado_proceso(proceso, BLOCKED); // desarrollar

    int respuesta;
    if (recv(fd_io, &respuesta, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(kernel_logger, "Error al recibir la respuesta de IO: %s", nombre_io);
        eliminar_paquete(paquete);
        return;
    }

    if (respuesta == OP_IO_COMPLETADA) {
        log_info(kernel_logger, "El IO ha completado la operación para el PID: %d", proceso->PID);
        // Aquí podemos actualizar el estado del PCB si es necesario
        proceso->ME[ESTADO_BLOQUEADO]++;  // Contabilizamos que el proceso estuvo bloqueado
    } else {
        log_error(kernel_logger, "Error en la respuesta de IO: %s", nombre_io);
    }


    eliminar_paquete(paquete);
}

dispositivo_io_t *buscar_dispositivo_io(char *nombre_io)
{
    for (int i = 0; i < list_size(dispositivos_ios_conectados); i++)
    {
        dispositivo_io_t *disp_io = list_get(dispositivos_ios_conectados, i);
        if (strcmp(disp_io->nombre, nombre_io) == 0)
        {
            return disp_io;
        }
    }
    return NULL;
}




*/