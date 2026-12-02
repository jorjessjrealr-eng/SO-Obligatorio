#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "cantina.h"
#include "cocina.h"
#include "salon.h"

int llegaComenzal() {
  int c = getchar();
  if (c == EOF) return -1;
  if (c == '\n') return 1;
  int salir = (c == 'q');
  while (c != '\n' && c != EOF) {
    c = getchar();
    if (c != '\n' && c != EOF) salir = 0;
  }
  return salir ? -1 : 0;
}

int main() {
  srand(time(NULL));

  inicializarMesas(mesas);
  iniciar(&cola);

  sem_init(&mostradorVacio, 0, STOCK_MOSTRADOR);
  sem_init(&mostradorLleno, 0, 0);
  sem_init(&heladeraVacia, 0, 0);
  sem_init(&heladeraLlena, 0, 0);
  sem_init(&mesas_vacias, 0, MESAS);
  sem_init(&mesas_llenas, 0, 0);
  sem_init(&mutex_platos, 0, 1);
  sem_init(&mutex_flanes, 0, 1);
  sem_init(&mutex_cola, 0, 1);
  sem_init(&mutex_comenzales, 0, 1);
  sem_init(&mutex_print, 0, 1);

  pthread_t mozos[CANT_MOZOS], cocineros[CANT_COCINEROS], cocineroReponedor1;
  int idMozo[CANT_MOZOS] = {1, 2, 3, 4, 5};
  const char* nombreCocineros[CANT_COCINEROS] = {"Juan Pablo S.", "Carlitos F.", "Fernando A."};
  const char* nombreCocineroReponedor[COCINERO_REPONEDOR] = {"Ramon S."};

  for (int i = 0; i < CANT_COCINEROS; i++) {
    pthread_create(&cocineros[i], NULL, cocinero, nombreCocineros + i);
  }
  for (int i = 0; i < CANT_MOZOS; i++) {
    pthread_create(&mozos[i], NULL, mozo, &idMozo[i]);
  }
  pthread_create(&cocineroReponedor1, NULL, cocineroReponedor, nombreCocineroReponedor);

  int evento = 0;
  printf("[ENTER] = llega un comensal | [q] + [ENTER] = salir\n");
  while (evento != -1) {
    int numeroMesa = 0;
    int comenzales = 0;
    evento = llegaComenzal();
    if (evento == 1) {
      sem_wait(&mutex_comenzales);
        asignarMesa(mesas, &numeroMesa, &comenzales);
      sem_post(&mutex_comenzales);
      if (numeroMesa != -1) {
        sem_wait(&mutex_print);
        printf("Llegaron %d comenzales a la mesa [%d].\n", comenzales, numeroMesa);
        sem_post(&mutex_print);
        sem_wait(&mesas_vacias);
        sem_wait(&mutex_cola);
          encolar(&cola, numeroMesa - 1);
        sem_post(&mutex_cola);
        sem_post(&mesas_llenas);
      } else {
        sem_wait(&mutex_print);
        printf("Las mesas estan llenas, espere por favor.\n");
        sem_post(&mutex_print);
      }
    }
    imprimirMesas(mesas);
  }

  terminarMozos = true;
  for (int i = 0; i < CANT_MOZOS; i++) {
    sem_post(&mesas_llenas);
  }
  for (int i = 0; i < CANT_MOZOS; i++) {
    pthread_join(mozos[i], NULL);
  }

  terminarCocina = true;
  for (int i = 0; i < CANT_COCINEROS; i++) {
    sem_post(&mostradorVacio);
  }
  sem_post(&heladeraVacia);
  for (int i = 0; i < CANT_COCINEROS; i++) {
    pthread_join(cocineros[i], NULL);
  }
  pthread_join(cocineroReponedor1, NULL);

  sem_destroy(&mostradorVacio);
  sem_destroy(&mostradorLleno);
  sem_destroy(&heladeraVacia);
  sem_destroy(&heladeraLlena);
  sem_destroy(&mesas_vacias);
  sem_destroy(&mesas_llenas);
  sem_destroy(&mutex_platos);
  sem_destroy(&mutex_flanes);
  sem_destroy(&mutex_cola);
  sem_destroy(&mutex_comenzales);
  sem_destroy(&mutex_print);

  return 0;
}
