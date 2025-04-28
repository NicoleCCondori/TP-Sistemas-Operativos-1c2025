#include "operaciones_kernel.h"

bool check_interrupt(){
    bool value = true;
    pthread_mutex_lock(&mutex_cpu);
    value = interrupt;
    pthread_mutex_unlock(&mutex_cpu);

    return value;
}

