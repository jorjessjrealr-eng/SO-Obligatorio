#ifndef MESAS_H
#define MESAS_H

#include <stdbool.h>
#include "config.h"

typedef struct{
  int numero;
  int comenzales;
}Mesa;

void liberarMesa(Mesa* mesas, int indiceMesa);
void inicializarMesas(Mesa* mesas);
bool hayEspacio(Mesa* mesas);
void asignarMesa(Mesa* mesas, int* numeroMesa, int* comenzales);
void imprimirMesas(Mesa* mesas);

#endif
