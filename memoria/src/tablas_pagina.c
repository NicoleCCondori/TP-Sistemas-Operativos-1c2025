#include"../include/tablas_paginas.h"


void iniciar_memoria_usuario(){

    memoria_usuario = malloc(tamanio_memoria);
    memset(memoria_usuario, 0, tamanio_memoria);

    cantidad_marcos = tamanio_memoria / tamanio_pagina; //si no fuesen multiplos habria bytes de sobra

    int bytes_bitmap = (cantidad_marcos +7)/8;  //esto me da el entero mayor

    char* bloque_bitmap = calloc(bytes_bitmap, sizeof(char));   //reservo el espacio para almacenar esos bit(iniciados en 0)

    if (!bloque_bitmap) {
        log_error(logger, "No se pudo reservar memoria para el bitmap de marcos");
        abort();
    }


    bitmap_marcos = bitarray_create_with_mode(bloque_bitmap, bytes_bitmap, LSB_FIRST);
    if (!bitmap_marcos) {
        log_error(logger, "No se pudo crear el bitarray de marcos");
        abort();
    }

    log_debug(logger, "Memoria de usuario inicializada con %d marcos de %d bytes\n", cantidad_marcos, tamanio_pagina);
}

int contar_marcos_libres(){
    int libres = 0;
    for(int i=0;i <cantidad_marcos; i++){
        if (!bitarray_test_bit(bitmap_marcos, i)) libres++;
    }
    return libres;
}


int calcular_cantidad_paginas(uint32_t size_proceso) {
    return (size_proceso + tamanio_pagina - 1) / tamanio_pagina;  //calculo que permite redondear al valor entero superior
}

bool crear_tablas_para_proceso(t_PCB* pcb) { 
    pcb->cant_pag = calcular_cantidad_paginas(pcb->size);

    //verifico de no recibir un proceso cuyo tamanio sea mayor a la memoria disponible
    if(pcb->cant_pag > pow(entradas_tabla,cantidad_niveles)){
        log_error(logger, "El proceso requiere más páginas (%d) que las posibles (%f)", pcb->cant_pag, pow(entradas_tabla,cantidad_niveles));
    return false;
    }

    int libres = contar_marcos_libres();
    if (libres < pcb->cant_pag) return false;

    int paginas_restantes = pcb->cant_pag;

    int nro_pagina_base = 0;
    pcb->tabla_raiz = crear_tabla_recursiva(1, &paginas_restantes, &nro_pagina_base);
    return pcb->tabla_raiz != NULL;
}






/*
visualmente para 2 nivveles con 4 entradas por tabla tendria lo siguiente

nivel 1: tabla_raiz
├── [0] → tabla_nivel_t* subtabla_0
│       ├── [0] → entrada_pagina_0 (nro_pagina = 0)
│       ├── [1] → entrada_pagina_1 (nro_pagina = 1)
│       ├── [2] → entrada_pagina_2 (nro_pagina = 2)
│       └── [3] → entrada_pagina_3 (nro_pagina = 3)
├── [1] → tabla_nivel_t* subtabla_1
│       ├── [0] → entrada_pagina_4 (nro_pagina = 4)
│       └── [1] → entrada_pagina_5 (nro_pagina = 5)
├── [2] → NULL         
└── [3] → NULL

*/
tabla_nivel_t* crear_tabla_recursiva(int nivel_actual, int* paginas_restantes, int* nro_pagina_base) {
    tabla_nivel_t* tabla = malloc(sizeof(tabla_nivel_t));   
    tabla->nivel = nivel_actual;
    tabla->entradas = calloc(entradas_tabla, sizeof(void*));    //inicio cada puntero en null, necesario para que no quede ningun puntero sin uso con algun valor

    for (int i = 0; i < entradas_tabla && *paginas_restantes > 0; i++) {
        if (nivel_actual == cantidad_niveles) {
            // Estamos en el ultimo nivel: crear entrada de página
            entrada_pagina_t* entrada = malloc(sizeof(entrada_pagina_t));
            entrada->presente = false;         // marco aun no asignado
            entrada->marco = -1;
            entrada->en_swap = false;
            entrada->nro_pagina = (*nro_pagina_base)++;  // la identificamos de 0 a n

            tabla->entradas[i] = entrada;

            (*paginas_restantes)--;
            
        } else {
            // Nivel intermedio: crear tabla de nivel inferior
            tabla->entradas[i] = crear_tabla_recursiva(nivel_actual + 1, paginas_restantes, nro_pagina_base);
        }
    }

    return tabla;
}




int obtener_marco_libre() {
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!bitarray_test_bit(bitmap_marcos,i)) {  //si esta  libre
            bitarray_set_bit(bitmap_marcos,i); // lo marcamos como ocupado
            return i;
        }
    }
    return -1; // no hay marco libre
}

void asignar_marcos_a_paginas(t_PCB* pcb, tabla_nivel_t* tabla) {
    
    //retardo_respuesta();
    pcb->acceso_tabla++;

    if (tabla->nivel == cantidad_niveles) {
        // Estamos en el ultimo nivel: asignar marcos
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] == NULL) continue;       //solo asigno hasta la cantidad de paginas que solicite al crear la tabla

            entrada_pagina_t* entrada = (entrada_pagina_t*) tabla->entradas[i];
            int marco = obtener_marco_libre();

            if (marco != -1) {
                entrada->marco = marco;
                entrada->presente = true;
                entrada->en_swap = false;
            } else {
                // No deberia pasar porque ya valide antes, pero por las dudas:
                entrada->marco = -1;
                entrada->presente = false;
                entrada->en_swap = true;
            }
        }
    } else {
        // Nivel intermedio: seguir bajando
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] != NULL) {
                asignar_marcos_a_paginas(pcb, (tabla_nivel_t*) tabla->entradas[i]);
            }
        }
    }
}

void liberar_marcos_memoria(tabla_nivel_t* tabla) {
    retardo_respuesta();
    if (tabla == NULL) return;

    for (int i = 0; i < entradas_tabla; i++) {
        if (tabla->entradas[i] == NULL) continue;

        if (tabla->nivel == cantidad_niveles) {
            entrada_pagina_t* entrada = (entrada_pagina_t*) tabla->entradas[i];

            if (entrada->presente && entrada->marco != -1) {
               
                bitarray_clean_bit(bitmap_marcos, entrada->marco);

                memset(memoria_usuario + entrada->marco * tamanio_pagina, 0, tamanio_pagina); // opcional
            }

        } else {
            liberar_marcos_memoria((tabla_nivel_t*) tabla->entradas[i]);
        }
    }
}

/*
al iniciar un proceso en memoria deberia tener algo como:

mutex_lock(&bitmap_marcos)
if((crear_tabla_para_proceso)){
(asignar_marcos_a _paginas)
}else{
    no hay espacio suficiente
}
mutex_unlock(&bitmap_marcos)
*/


void liberar_tabla_recursiva(tabla_nivel_t* tabla) {
    if (tabla == NULL) return;

    for (int i = 0; i < entradas_tabla; i++) {
        if (tabla->entradas[i] == NULL) continue;

        if (tabla->nivel == cantidad_niveles) {
            // Último nivel: liberar entrada de página
            entrada_pagina_t* entrada = (entrada_pagina_t*) tabla->entradas[i];
            free(entrada);
        } else {
            // Nivel intermedio: liberar subtabla recursivamente
            tabla_nivel_t* subtabla = (tabla_nivel_t*) tabla->entradas[i];
            liberar_tabla_recursiva(subtabla);
        }
    }

    // Liberar el array de entradas y la tabla misma
    free(tabla->entradas);
    free(tabla);
}


int obtener_marco_desde_tabla(t_PCB* pcb, tabla_nivel_t* tabla_raiz, uint32_t* entradas_nivel) {
    tabla_nivel_t* actual = tabla_raiz;

    for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
        pcb->acceso_tabla++;          // Contar acceso a tabla en cada nivel
        retardo_respuesta();          // Simular retardo por acceso a tabla
        uint32_t indice = entradas_nivel[nivel];
        if (indice >= entradas_tabla || actual->entradas[indice] == NULL) {
            log_error(logger, "Acceso inválido: índice fuera de rango o entrada nula en nivel %d", nivel + 1);
            return -1;
        }

        if (nivel == cantidad_niveles - 1) {
            entrada_pagina_t* entrada = (entrada_pagina_t*) actual->entradas[indice];
            return entrada->marco;
        } else {
            actual = (tabla_nivel_t*) actual->entradas[indice];
        }
    }

    return -1;  // En caso de error inesperado
}


void copiar_paginas_a_buffer(t_PCB* pcb, tabla_nivel_t* tabla, char* buffer, size_t* offset) {
    if (tabla->nivel == cantidad_niveles) {
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] == NULL) continue;

            entrada_pagina_t* entrada = (entrada_pagina_t*)tabla->entradas[i];

            if (entrada->presente) {
                pcb->lecturas++;
                retardo_respuesta();
                void* origen = memoria_usuario + entrada->marco * tamanio_pagina;
                memcpy(buffer + *offset, origen, tamanio_pagina);
                *offset += tamanio_pagina;
            }
        }
    } else {
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] != NULL) {
                copiar_paginas_a_buffer(pcb, (tabla_nivel_t*)tabla->entradas[i], buffer, offset);
            }
        }
    }
}

