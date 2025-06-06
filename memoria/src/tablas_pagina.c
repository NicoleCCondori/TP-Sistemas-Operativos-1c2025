#include"../include/tablas_paginas.h"


void iniciar_memoria_usuario(){

    memoria_usuario = malloc(tamanio_memoria);
    cantidad_marcos = tamanio_memoria / tamanio_pagina; //podrian ser double??

    bitmap_marcos = calloc(cantidad_marcos, sizeof(bool));  //0(false): libre ||1(true):ocupado
}

bool crear_tablas_para_proceso(t_PCB* pcb) {
    pcb->cant_pag = calcular_cantidad_paginas(pcb->size);

    int libres = contar_marcos_libres();
    if (libres < pcb->cant_pag) return false;

    int paginas_restantes = pcb->cant_pag;

    pcb->tabla_raiz = crear_tabla_recursiva(1, &paginas_restantes, 0);
    return pcb->tabla_raiz != NULL;
}

int calcular_cantidad_paginas(uint32_t size_proceso) {
    return (size_proceso + tamanio_pagina - 1) / tamanio_pagina;  
}

int contar_marcos_libres(){
    int libres = 0;
    for(int i=0;i <cantidad_marcos; i++){
        if (!bitmap_marcos[i]) libres++;
    }
    return libres;
}



// max_paginas = entradas_por_tabla ^ (cantidad_niveles)   si es necesario agregar en algun lugar esta verificacion(no se deberia aceptar un proceso de mayor paginas al maximo disponible)

tabla_nivel_t* crear_tabla_recursiva(int nivel_actual, int* paginas_restantes, int nro_pagina_base) {
    tabla_nivel_t* tabla = malloc(sizeof(tabla_nivel_t));
    tabla->nivel = nivel_actual;
    tabla->entradas = calloc(entradas_tabla, sizeof(void*));

    for (int i = 0; i < entradas_tabla && *paginas_restantes > 0; i++) {
        if (nivel_actual == cantidad_niveles) {
            // Estamos en el ultimo nivel: crear entrada de página
            entrada_pagina_t* entrada = malloc(sizeof(entrada_pagina_t));
            entrada->presente = false;         // marco aun no asignado
            entrada->marco = -1;
            entrada->en_swap = false;
            entrada->nro_pagina = nro_pagina_base++;  // la identificamos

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
        if (!bitmap_marcos[i]) {
            bitmap_marcos[i] = true; // lo marcamos como ocupado
            return i;
        }
    }
    return -1; // no hay marco libre
}

void asignar_marcos_a_paginas(tabla_nivel_t* tabla) {
    if (tabla->nivel == cantidad_niveles) {
        // Estamos en el ultimo nivel: asignar marcos
        for (int i = 0; i < entradas_tabla; i++) {
            if (tabla->entradas[i] == NULL) continue;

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
                asignar_marcos_a_paginas((tabla_nivel_t*) tabla->entradas[i]);
            }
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
