#include "cantina.h"

Mesa mesas[MESAS];

Cola cola;

int platos = 0, flanes = MAX_FLANES;
atomic_bool terminarMozos = false, terminarCocina = false;
sem_t mostradorVacio, mostradorLleno, mesas_llenas, mesas_vacias, heladeraVacia, heladeraLlena,
    mutex_platos, mutex_flanes, mutex_cola, mutex_comenzales, mutex_print;
