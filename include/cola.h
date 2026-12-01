#ifndef COLA_H
#define COLA_H

#include <stdbool.h>

#define MAX_COLA 33

typedef struct {
  int datos[MAX_COLA];
  int frente;
  int final;
  int cantidad;
} Cola;

void iniciar(Cola *c);
bool vacia(Cola *c);
bool llena(Cola *c);
bool encolar(Cola *c, int x);
bool desencolar(Cola *c, int *x);

#endif
