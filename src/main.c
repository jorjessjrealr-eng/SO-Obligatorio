#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include "cola.h"

#define STOCK_HELADERA 20
#define STOCK_MOSTRADOR 27
#define MESAS 33
#define MAX_FLANES 25

typedef struct{
  int numero;
  int comenzales;
  int atencion;
}Mesa;
Mesa mesas[33];

Cola colaFlanes, colaAlbondigas;

int platos = 0, flanes = 0;
sem_t mostrador_vacio, mostrador_lleno, mesas_llenas_flanes, mesas_llenas_albondigas, mesas_vacias, heladeraVacia, heladeraLlena,
    mutex_platos, mutex_flanes, mutex_atencion, mutex_colaFlanes, mutex_colaAlbondigas, mutex_comenzales, mutex_print;

void liberarMesa(Mesa* mesas, int numeroMesa){
  mesas[numeroMesa].comenzales = 0;
  mesas[numeroMesa].atencion = 0;
}

void *cocinero(void* argumento) {
  char** ptr = (char**) argumento;
  int preparados = 0;
  while (1) {
    sleep(1);
    int platosActuales = 0;
    sem_wait(&mostrador_vacio);
    sem_wait(&mutex_platos);
    platos++;
    platosActuales = platos;
    sem_post(&mutex_platos);
    sem_post(&mostrador_lleno);
    preparados++;
    sem_wait(&mutex_print);
    printf("%s preparo %d platos en total. Ahora hay: %d\n", *ptr, preparados, platosActuales);
    sem_post(&mutex_print);
  }
}

void *mozoAlbondigas(void *argumento) {
  int* ptr = (int *) argumento;
  while (1) {
    sleep(3);
    // printf("Mozo [%d] esta esperando que haya una mesa para atender.\n", *ptr);
    int indiceMesa = 0;
    sem_wait(&mesas_llenas_albondigas);
      sem_wait(&mutex_colaAlbondigas);
        desencolar(&colaAlbondigas, &indiceMesa);
      sem_post(&mutex_colaAlbondigas);
    int cantidadAlbondigas = mesas[indiceMesa].comenzales;
    sem_wait(&mutex_print);
      printf("Mozo [%d] fue a atender la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
    sem_post(&mutex_print);
    int cantidadPlatosTomados = 0;
    int platosRestantes = 0;
    while(cantidadAlbondigas > 0){
      sem_wait(&mostrador_lleno);
        sem_wait(&mutex_platos);
          platos--;
          platosRestantes = platos;
          cantidadAlbondigas--;
          cantidadPlatosTomados++;
        sem_post(&mutex_platos);
      sem_post(&mostrador_vacio);
    }
    sem_wait(&mutex_print);
      if(cantidadPlatosTomados == 1){
        printf("Mozo [%d] tomo un plato de albondigas. Ahora hay: %d\n", *ptr, platosRestantes);
        printf("El mozo [%d] entrego un platillo de albondigas a la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
      }else{
        printf("Mozo [%d] tomo %d platos de albondigas. Ahora hay: %d\n", *ptr, cantidadPlatosTomados, platosRestantes);
        printf("El mozo [%d] entrego %d platillos de albondigas a la mesa %d.\n", *ptr, cantidadPlatosTomados, mesas[indiceMesa].numero);
      }
    sem_post(&mutex_print);
    sem_wait(&mutex_atencion);
      mesas[indiceMesa].atencion++;
      if(mesas[indiceMesa].atencion == 2){
        sem_wait(&mutex_comenzales);
        liberarMesa(mesas, indiceMesa);
        sem_post(&mutex_comenzales);
        sem_post(&mesas_vacias);
        sem_wait(&mutex_print);
          printf("El mozo [%d] libero la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
        sem_post(&mutex_print);
      }
    sem_post(&mutex_atencion);
  }
}

void* cocineroReponedor(void* argumento){
  char** nombreCocinero = (char**) argumento;
  while(1){
    sem_wait(&heladeraVacia);
      flanes = MAX_FLANES;
      sem_wait(&mutex_print);
        printf("El cocinero %s repuso los flanes, ahora hay %d.\n", *nombreCocinero, MAX_FLANES);
      sem_post(&mutex_print);
    sem_post(&heladeraLlena);
  }
}

void* mozoFlanes(void* argumento){
  int* ptr = (int*) argumento;
  while(1){
    // printf("Mozo [%d] esta esperando que haya una mesa para atender.\n", *ptr);
    int indiceMesa = 0;
    sem_wait(&mesas_llenas_flanes);
      sem_wait(&mutex_colaFlanes);
        desencolar(&colaFlanes, &indiceMesa);
      sem_post(&mutex_colaFlanes);
    int cantidadFlanes = mesas[indiceMesa].comenzales;
    sem_wait(&mutex_print);
      printf("Mozo [%d] fue a atender la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
    sem_post(&mutex_print);
    int cantidadFlanesEntragos = 0;
    while(cantidadFlanes > 0){
      sem_wait(&mutex_flanes);
      if(flanes == 0){
        sem_wait(&mutex_print);
          printf("El mozo [%d] se dio cuenta que no habia flanes,\nentonces le aviso al reponedor.\n", *ptr);
        sem_post(&mutex_print);
        sem_post(&heladeraVacia);
        sem_wait(&heladeraLlena);
      }
        flanes--;
        cantidadFlanes--;
        cantidadFlanesEntragos++;
      sem_post(&mutex_flanes);
      sleep(1);
    }
    sem_wait(&mutex_print);
      if(cantidadFlanesEntragos == 1){
        printf("Mozo [%d] tomo un flan de la heladera.\n", *ptr);
        printf("El mozo [%d] entrego un flan en la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
      }else{
        printf("Mozo [%d] tomo %d flanes de la heladera.\n", *ptr, cantidadFlanesEntragos);
        printf("El mozo [%d] entrego %d flanes a la mesa %d.\n", *ptr, cantidadFlanesEntragos, mesas[indiceMesa].numero);
      }
    sem_post(&mutex_print);
    sem_wait(&mutex_atencion);
    mesas[indiceMesa].atencion++;
    if(mesas[indiceMesa].atencion == 2){
      sem_wait(&mutex_comenzales);
      liberarMesa(mesas, indiceMesa);
      sem_post(&mutex_comenzales);
      sem_post(&mesas_vacias);
      sem_wait(&mutex_print);
        printf("El mozo [%d] libero la mesa %d.\n", *ptr, mesas[indiceMesa].numero);
      sem_post(&mutex_print);
    }
    sem_post(&mutex_atencion);
  }
}

bool llegaComenzal() {
  int c = getchar();
  if (c == '\n') return true;
  while (c != '\n' && c != EOF) {
    c = getchar();
  }
  return false;
}

void inicializarMesas(Mesa* mesas) {
  for (int i = 0; i < MESAS; i++) {
    mesas[i].numero = i + 1;
    mesas[i].comenzales = 0;
    mesas[i].atencion = 0;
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
  *comenzales = rand() % 4 + 1;
  mesas[i].comenzales = *comenzales;
  *numeroMesa = mesas[i].numero;
}

void imprimirMesas(Mesa* mesas) {
  sem_wait(&mutex_print);
  for (int i = 0; i < MESAS; i++) {
    if (mesas[i].numero % 2 == 0 || mesas[i].numero == MESAS) {
      printf("Mesa numero %d tiene %d comenzales.\n", mesas[i].numero, mesas[i].comenzales);
    } else {
      printf("Mesa numero %d tiene %d comenzales.     ", mesas[i].numero, mesas[i].comenzales);
    }
  }
  sem_post(&mutex_print);
}

int main() {
    srand(time(NULL));

    inicializarMesas(mesas);
    iniciar(&colaFlanes);
    iniciar(&colaAlbondigas);

    sem_init(&mostrador_vacio, 0, STOCK_MOSTRADOR);
    sem_init(&mostrador_lleno, 0, 0);
    sem_init(&heladeraVacia, 0, 0);
    sem_init(&heladeraLlena, 0, 0);
    sem_init(&mesas_vacias, 0, MESAS);
    sem_init(&mesas_llenas_flanes, 0, 0);
    sem_init(&mesas_llenas_albondigas, 0, 0);
    sem_init(&mutex_platos, 0, 1);
    sem_init(&mutex_flanes, 0, 1);
    sem_init(&mutex_atencion, 0, 1);
    sem_init(&mutex_colaFlanes, 0, 1);
    sem_init(&mutex_colaAlbondigas, 0, 1);
    sem_init(&mutex_comenzales, 0, 1);
    sem_init(&mutex_print, 0, 1);

    pthread_t
    mozoAlbondigas1,
    mozoAlbondigas2,
    mozoAlbondigas3,
    mozoFlanes1,
    mozoFlanes2,
    cocineroReponedor1,
    cocinero1,
    cocinero2,
    cocinero3;
    int idMozoAlbondigas[3] = {1, 2, 3};
    int idMozoFlanes[2] = {4, 5};
    const char* nombreCocineros[4] = {"Juan Pablo S.", "Carlitos F.", "Fernando A.", "Ramon S."};

    pthread_create(&cocinero1, NULL, cocinero, nombreCocineros);
    pthread_create(&cocinero2, NULL, cocinero, nombreCocineros+1);
    pthread_create(&cocinero3, NULL, cocinero, nombreCocineros+2);
    pthread_create(&mozoAlbondigas1, NULL, mozoAlbondigas, &idMozoAlbondigas[0]);
    pthread_create(&mozoAlbondigas2, NULL, mozoAlbondigas, &idMozoAlbondigas[1]);
    pthread_create(&mozoAlbondigas3, NULL, mozoAlbondigas, &idMozoAlbondigas[2]);
    pthread_create(&mozoFlanes1, NULL, mozoFlanes, &idMozoFlanes[0]);
    pthread_create(&mozoFlanes2, NULL, mozoFlanes, &idMozoFlanes[1]);
    pthread_create(&cocineroReponedor1, NULL, cocineroReponedor, nombreCocineros+3);

    while (1) {
      imprimirMesas(mesas);
      int numeroMesa = 0;
      int comenzales = 0;
      if (llegaComenzal()) {
        sem_wait(&mutex_comenzales);
        asignarMesa(mesas, &numeroMesa, &comenzales);
        sem_post(&mutex_comenzales);
        if (numeroMesa != -1) {
          int indiceMesa = numeroMesa - 1;
          sem_wait(&mutex_print);
            if(comenzales == 1){
              printf("Llego un comenzal a la mesa [%d].\n", numeroMesa);
            }
            else{
              printf("Llegaron %d comenzales a la mesa [%d].\n", comenzales, numeroMesa);
            }
          sem_post(&mutex_print);
          sem_wait(&mesas_vacias);
          sem_wait(&mutex_colaFlanes);
            encolar(&colaFlanes, indiceMesa);
          sem_post(&mutex_colaFlanes);
          sem_post(&mesas_llenas_flanes);
          sem_wait(&mutex_colaAlbondigas);
            encolar(&colaAlbondigas, indiceMesa);
          sem_post(&mutex_colaAlbondigas);
          sem_post(&mesas_llenas_albondigas);
        } else {
          sem_wait(&mutex_print);
            printf("Las mesas estan llenas, espere por favor.\n");
          sem_post(&mutex_print);
        }
      }
    }

    //no se precisan porque igualemente voy a cortar con ctrl+c.
    // pthread_join(cocinero1, NULL);
    // pthread_join(mozoAlbondigas1, NULL);
    // pthread_join(mozoAlbondigas2, NULL);

    return 0;
}
