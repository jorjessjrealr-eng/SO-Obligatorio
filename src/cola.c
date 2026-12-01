#include "cola.h"

void iniciar(Cola *c) {
  c->frente = 0;
  c->final = 0;
  c->cantidad = 0;
}

bool vacia(Cola *c) {
  return c->cantidad == 0;
}

bool llena(Cola *c) {
  return c->cantidad == MAX_COLA;
}

bool encolar(Cola *c, int x) {
  if (llena(c)) return false;
  c->datos[c->final] = x;
  c->final = (c->final + 1) % MAX_COLA;
  c->cantidad++;
  return true;
}

bool desencolar(Cola *c, int *x) {
  if (vacia(c)) return false;
  *x = c->datos[c->frente];
  c->frente = (c->frente + 1) % MAX_COLA;
  c->cantidad--;
  return true;
}
