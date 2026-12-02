#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include "cantina.h"
#include "cocina.h"

void *cocinero(void* argumento) {
  const char** ptr = ( const char**) argumento;
  while (!terminarCocina) {
    sleep(1);
    sem_wait(&mostradorVacio);
      if (terminarCocina) break;
      sem_wait(&mutex_platos);
        platos++;
        sem_wait(&mutex_print);
        printf("%s preparo un plato. Ahora hay: %d\n", *ptr, platos);
        sem_post(&mutex_print);
      sem_post(&mutex_platos);
    sem_post(&mostradorLleno);
  }
  pthread_exit(NULL);
}

void* cocineroReponedor(void* argumento){
  const char** nombreCocinero = (const char**) argumento;
  while(!terminarCocina){
    sem_wait(&heladeraVacia);
      if(terminarCocina) break;
      flanes = MAX_FLANES;
      sem_wait(&mutex_print);
      printf("El cocinero %s repuso los flanes, ahora hay %d.\n", *nombreCocinero, MAX_FLANES);
      sem_post(&mutex_print);
    sem_post(&heladeraLlena);
  }
  pthread_exit(NULL);
}
