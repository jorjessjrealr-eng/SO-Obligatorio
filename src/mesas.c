#include <stdio.h>
#include <stdlib.h>
#include "cantina.h"

void liberarMesa(Mesa* mesas, int indiceMesa){
  mesas[indiceMesa].comenzales = 0;
}

void inicializarMesas(Mesa* mesas) {
  for (int i = 0; i < MESAS; i++) {
    mesas[i].numero = i + 1;
    mesas[i].comenzales = 0;
  }
}

bool hayEspacio(Mesa* mesas) {
  for (int i = 0; i < MESAS; i++) {
    if (mesas[i].comenzales == 0) {
      return true;
    }
  }
  return false;
}

void asignarMesa(Mesa* mesas, int* numeroMesa, int* comenzales) {
  if (!hayEspacio(mesas)) {
    *numeroMesa = -1;
    return;
  }
  int i;
  do {
    i = rand() % MESAS;
  } while (mesas[i].comenzales != 0);
  *comenzales = rand() % (MAX_COMENZALES_POR_MESA - MIN_COMENSALES_POR_MESA + 1) + MIN_COMENSALES_POR_MESA;
  mesas[i].comenzales = *comenzales;
  *numeroMesa = mesas[i].numero;
}

void imprimirMesas(Mesa* mesas) {
  sem_wait(&mutex_comenzales);
  sem_wait(&mutex_print);
  for (int i = 0; i < MESAS; i++) {
    if (mesas[i].numero % 2 == 0 || mesas[i].numero == MESAS) {
      printf("Mesa numero %d tiene %d comenzales.\n", mesas[i].numero, mesas[i].comenzales);
    } else {
      printf("Mesa numero %d tiene %d comenzales.     ", mesas[i].numero, mesas[i].comenzales);
    }
  }
  sem_post(&mutex_print);
  sem_post(&mutex_comenzales);
}
