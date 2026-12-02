#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include "cantina.h"
#include "salon.h"

void* mozo(void* argumento){
  int* ptr = (int*) argumento;
  while(!terminarMozos){
    int indiceMesa = 0;
    sem_wait(&mesas_llenas);
      if(terminarMozos) break;
      sem_wait(&mutex_cola);
        desencolar(&cola, &indiceMesa);
      sem_post(&mutex_cola);
    int comenzales = mesas[indiceMesa].comenzales;
    sem_wait(&mutex_print);
    printf("Mozo [%d] fue a atender la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
    sem_post(&mutex_print);

    int pendientes = comenzales;
    while(pendientes > 0){
      int lote = pendientes < MAX_PLATOS_POR_MOZO ? pendientes : MAX_PLATOS_POR_MOZO;
      int platosRestantes = 0;
      for(int i = 0; i < lote; i++){
        sem_wait(&mostradorLleno);
          sem_wait(&mutex_platos);
            platos--;
            platosRestantes = platos;
          sem_post(&mutex_platos);
        sem_post(&mostradorVacio);
      }
      sem_wait(&mutex_print);
      printf("Mozo [%d] tomo %d platos de albondigas. Ahora hay: %d\n", *ptr, lote, platosRestantes);
      printf("El mozo [%d] entrego %d platos de albondigas a la mesa %d.\n", *ptr, lote, mesas[indiceMesa].numero);
      sem_post(&mutex_print);
      pendientes -= lote;
    }

    pendientes = comenzales;
    while(pendientes > 0){
      int lote = pendientes < MAX_FLANES_POR_MOZO ? pendientes : MAX_FLANES_POR_MOZO;
      for(int i = 0; i < lote; i++){
        sem_wait(&mutex_flanes);
          if(flanes == 0){
            sem_wait(&mutex_print);
            printf("El mozo [%d] se dio cuenta que no habia flanes,\nentonces le aviso al reponedor.\n", *ptr);
            sem_post(&mutex_print);
            sem_post(&heladeraVacia);
            sem_wait(&heladeraLlena);
          }
          flanes--;
        sem_post(&mutex_flanes);
        sleep(1);
      }
      sem_wait(&mutex_print);
      printf("Mozo [%d] tomo %d flanes de la heladera.\n", *ptr, lote);
      printf("El mozo [%d] entrego %d flanes a la mesa %d.\n", *ptr, lote, mesas[indiceMesa].numero);
      sem_post(&mutex_print);
      pendientes -= lote;
    }

    sem_wait(&mutex_comenzales);
      liberarMesa(mesas, indiceMesa);
    sem_post(&mutex_comenzales);
    sem_post(&mesas_vacias);
    sem_wait(&mutex_print);
    printf("El mozo [%d] libero la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
    sem_post(&mutex_print);
  }
  pthread_exit(NULL);
}
