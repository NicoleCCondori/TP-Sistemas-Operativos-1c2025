#include"../include/manejo_swap.h"




void iniciar_swap(){
    swap_admin.path_swap = path_swapfile;
    swap_admin.tam_pagina = tamanio_pagina;
    swap_admin.cant_marcos = cantidad_marcos * FACTOR_SWAP;
    
    int tamanio_inicial = swap_admin.cant_marcos * tamanio_pagina;
    swap_admin.archivo_swap = fopen(path_swapfile, "w+b");

    if (!swap_admin.archivo_swap) {
        log_error(logger, "No se pudo abrir el archivo de swap");
        abort();
    }

    //reservo espacio en disco para el archivo swap especificando el tamanio
    if (ftruncate(fileno(swap_admin.archivo_swap),tamanio_inicial) != 0) {
        log_error(logger,"No se pudo inicializar el archivo swap con ftruncate");
        abort();
    }

    //calculo los bytes necesarios para el bitarray
    int bytes_bitmap = (swap_admin.cant_marcos+7)/8;

    //reservo el buffer limpio para el bitmap
    swap_admin.bitmap_swap_buffer = calloc(bytes_bitmap, sizeof(char));
    if (!swap_admin.bitmap_swap_buffer) {
        log_error(logger, "No se pudo inicializar el buffer del bitmap de swap");
        abort();
    }

    //creo el bitarray
    swap_admin.bitmap_swap = bitarray_create_with_mode(swap_admin.bitmap_swap_buffer, bytes_bitmap, LSB_FIRST);
    if (!swap_admin.bitmap_swap) {
        log_error(logger, "No se pudo crear el bitarray de swap");
        abort();
    }
    

    log_debug(logger, "SWAP inicializado con %d marcos (%d bytes)\n",
           swap_admin.cant_marcos, tamanio_inicial);

}


//en caso de que se llene el espacio en swap(raro que pase pero por las dudas)
//mutex(bitmap_swap) antes y despues de llamar
void expandir_swap(){
    int nuevos_marcos = swap_admin.cant_marcos;  // Duplicamos
    int nueva_cantidad = swap_admin.cant_marcos + nuevos_marcos;

    // redimensiono el archivo con ftruncate
    int nuevo_tam_archivo = nueva_cantidad * swap_admin.tam_pagina;
    if (ftruncate(fileno(swap_admin.archivo_swap), nuevo_tam_archivo) != 0) {
        log_error(logger, "No se pudo ampliar el archivo de swap");
        abort();
    }


    int bytes_nuevo_bitmap = (nueva_cantidad + 7) / 8;

    //realloc del buffer
    char* nuevo_buffer = realloc(swap_admin.bitmap_swap_buffer, bytes_nuevo_bitmap);
    if (!nuevo_buffer) {
        log_error(logger, "No se pudo ampliar el buffer del bitmap de swap");
        abort();
    }

    //limpio la nueva parte del buffer
    int bytes_viejos = (swap_admin.cant_marcos + 7) / 8;
    memset(nuevo_buffer +bytes_viejos, 0, bytes_nuevo_bitmap-bytes_viejos); //inicio en 0 


    //actualizo puntero al buffer
    swap_admin.bitmap_swap_buffer=nuevo_buffer;

    //destruir bitarray anterior
    bitarray_destroy(swap_admin.bitmap_swap);
    swap_admin.bitmap_swap = bitarray_create_with_mode(swap_admin.bitmap_swap_buffer, bytes_nuevo_bitmap, LSB_FIRST);
    if (!swap_admin.bitmap_swap) {
        log_error(logger, "No se pudo recrear el bitarray de swap tras la expansión");
        abort();
    }

    swap_admin.cant_marcos = nueva_cantidad;

    log_debug(logger, "SWAP ampliado a %d marcos (%d bytes)\n", nueva_cantidad, nuevo_tam_archivo);
}




int asignar_marco_libre_swap(){
    for(int i=0; i< swap_admin.cant_marcos;i++){
        if(!bitarray_test_bit(swap_admin.bitmap_swap, i)){     //itero hasta encontrar uno libre
            bitarray_set_bit(swap_admin.bitmap_swap,i);    //reservo el espacio
            return i;
        }
    }

    //en este punto todos los espacios del bitmap estan ocupados

    expandir_swap();

    for(int i=0; i< swap_admin.cant_marcos;i++){
        if(!bitarray_test_bit(swap_admin.bitmap_swap, i)){     //itero hasta encontrar uno libre
            bitarray_set_bit(swap_admin.bitmap_swap,i);    //reservo el espacio
            return i;
        }
    }

    return -1;  //nunca deberia pasar esto
    
}


void escribir_pagina_en_swap(int marco_swap, void* pagina){
    fseek(swap_admin.archivo_swap , marco_swap* swap_admin.tam_pagina, SEEK_SET);
    fwrite(pagina, 1, swap_admin.tam_pagina, swap_admin.archivo_swap);
    fflush(swap_admin.archivo_swap);
}

void leer_pagina_de_swap(int marco_swap, void* destino){
    fseek(swap_admin.archivo_swap, marco_swap * swap_admin.tam_pagina, SEEK_SET);
    fread(destino, 1, swap_admin.tam_pagina, swap_admin.archivo_swap);
}


void liberar_marco_de_swap(int marco_swap){
    if(marco_swap>=0 &&marco_swap<swap_admin.cant_marcos){
        bitarray_clean_bit(swap_admin.bitmap_swap, marco_swap); //valor de marco de swap en 0
    }
}


//validar antes de usar que haya espacio suficiente en swap para la cantidad de paginas del proceso
void mover_proceso_a_swap(t_PCB* pcb){
    pthread_mutex_lock(&mutex_bitmap_marcos);
    pthread_mutex_lock(&mutex_swapfile);
    pthread_mutex_lock(&mutex_memoria_usuario);

    retardo_swap();
    pcb->bajadas_swap++;
    suspender_tabla(pcb->tabla_raiz,pcb );
    pcb->valido= false;

    //pcb->status = SUSPENDIDO; ===>>>discutir si agregar un estado SUSPENDIDO, o alcanza con indicar que las paginas esten en swap o agregar una lista de procesos en swap???
    pthread_mutex_unlock(&mutex_memoria_usuario);
    pthread_mutex_unlock(&mutex_bitmap_marcos);
    pthread_mutex_unlock(&mutex_swapfile);
}

void suspender_tabla(tabla_nivel_t* tabla, t_PCB* pcb) {
    //tabla_nivel_t* tabla = pcb->tabla_raiz;
    if (tabla->nivel == cantidad_niveles) {
        for (int i = 0; i < entradas_tabla; i++) {
            entrada_pagina_t* entrada = tabla->entradas[i];
            if (entrada == NULL) continue;

            if (entrada->presente && !entrada->en_swap) {
                int marco_memoria = entrada->marco;

                // Obtener marco en swap
                int marco_swap = asignar_marco_libre_swap();
                if (marco_swap == -1) {
                    log_error(logger, "No se pudo asignar marco en swap.");
                    abort();
                }

                // Copiar de memoria principal a buffer
                void* buffer = malloc(tamanio_pagina);
                memcpy(buffer, memoria_usuario + (marco_memoria * tamanio_pagina), tamanio_pagina);

                // Escribir en archivo SWAP
                escribir_pagina_en_swap(marco_swap, buffer);
                free(buffer);

                // Actualizar entrada
                entrada->presente = false;
                entrada->en_swap = true;
                entrada->marco = marco_swap;

                // Liberar marco de memoria
                bitarray_clean_bit(bitmap_marcos, marco_memoria);

                // Métricas
                //pcb->bajadas_swap++;

                log_debug(logger , "Página %d suspendida al marco swap %d.", entrada->nro_pagina, marco_swap);
            }
        }
    } else {
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] != NULL) {
                suspender_tabla((tabla_nivel_t*)tabla->entradas[i], pcb);
            }
        }
    }
}


//validar antes de usar que haya espacio suficiente para la cantidad de paginas del proceso
void desuspender_proceso(t_PCB* pcb) {

    retardo_swap();
    pcb->subidas_memoria++;
    desuspender_tabla(pcb->tabla_raiz,pcb);

    
    //metrica
    //pcb->subidas_memoria += pcb->cant_pag;

    //pcb->status = LISTO;  idem anterior
}

//lock(archivo); 
void desuspender_tabla(tabla_nivel_t* tabla, t_PCB* pcb) {
    //tabla_nivel_t* tabla = pcb->tabla_raiz;
    if (tabla->nivel == cantidad_niveles) {
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] == NULL) continue;

            entrada_pagina_t* entrada = (entrada_pagina_t*) tabla->entradas[i];

            if (entrada->en_swap && !entrada->presente) {
                int marco_memoria = obtener_marco_libre();

                if (marco_memoria == -1) {
                    log_error(logger, "No hay marcos libres en memoria principal para desuspender.");
                    abort();    //si validamos antes no deberia pasar
                }

                //leer la pagina desde SWAP
                void* destino = memoria_usuario + (marco_memoria * tamanio_pagina);
                leer_pagina_de_swap(entrada->marco, destino);

                //libero marco de swap
                liberar_marco_de_swap(entrada->marco);

                //actualizo entrada
                entrada->marco = marco_memoria;
                entrada->presente = true;
                entrada->en_swap = false;

            }
        }
    } else {
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] != NULL) {
                desuspender_tabla((tabla_nivel_t*) tabla->entradas[i],pcb);
            }
        }
    }
}

void liberar_marcos_swap(tabla_nivel_t* tabla) {
    retardo_swap();
    if (tabla == NULL) return;

    for (int i = 0; i < entradas_tabla; i++) {
        if (tabla->entradas[i] == NULL) continue;

        if (tabla->nivel == cantidad_niveles) {
            entrada_pagina_t* entrada = (entrada_pagina_t*) tabla->entradas[i];

            if (entrada->en_swap && entrada->marco != -1) {
               
                bitarray_clean_bit(swap_admin.bitmap_swap, entrada->marco);

                limpiar_marco_en_swap(entrada->marco); // borro el contenido en el marco de swap
            }

        } else {
            liberar_marcos_swap((tabla_nivel_t*) tabla->entradas[i]);
        }
    }
}

void limpiar_marco_en_swap(int marco_swap) {
    /*FILE* swapfile = fopen("swapfile.bin", "r+b");
    if (!swapfile) {
        log_error(logger, "No se pudo abrir swapfile.bin para limpiar marco %d", marco_swap);
        return;
    }*/
    //pthread_mutex_lock(&mutex_swapfile);  // Protege el acceso concurrente

    fseek(swap_admin.archivo_swap, marco_swap * tamanio_pagina, SEEK_SET);
    char* buffer = calloc(tamanio_pagina, 1);
    fwrite(buffer, tamanio_pagina, 1, swap_admin.archivo_swap);
    fflush(swap_admin.archivo_swap);  // Asegura escritura inmediata

    free(buffer);

    //pthread_mutex_unlock(&mutex_swapfile);


    //fclose(swapfile);
}

