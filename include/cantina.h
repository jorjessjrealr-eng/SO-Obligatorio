#ifndef CANTINA_H
#define CANTINA_H

#include <semaphore.h>
#include <stdatomic.h>
#include "config.h"
#include "mesas.h"
#include "cola.h"

extern Mesa mesas[MESAS];
extern Cola cola;

extern int platos, flanes;
extern atomic_bool terminarMozos, terminarCocina;

extern sem_t mostradorVacio, mostradorLleno, mesas_llenas, mesas_vacias,
             heladeraVacia, heladeraLlena,
             mutex_platos, mutex_flanes, mutex_cola, mutex_comenzales, mutex_print;

#endif
