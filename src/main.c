#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include "cola.h"
#include <stdatomic.h>

#define STOCK_MOSTRADOR 27
#define MESAS 33
#define CANT_COCINEROS 3
#define CANT_MOZOS 5
#define CANT_COCINERO_REPONEDOR 1
#define MAX_FLANES 25
#define MAX_FLANES_POR_MOZO 6
#define MAX_PLATOS_POR_MOZO 4
#define MAX_COMENZALES_POR_MESA 4
#define MIN_COMENSALES_POR_MESA 1

_Static_assert(MAX_COMENZALES_POR_MESA <= MAX_PLATOS_POR_MOZO, "una bandeja no alcanza para una mesa");

typedef struct{
  int numero;
  int comenzales;
}Mesa;
Mesa mesas[MESAS];

Cola cola;

int platos = 0, flanes = MAX_FLANES;
atomic_bool terminarMozos = false, terminarCocina = false;
sem_t mostradorVacio, mostradorLleno, mesas_llenas, mesas_vacias, heladeraVacia, heladeraLlena,
    mutex_platos, mutex_flanes, mutex_cola, mutex_comenzales, mutex_print;

void liberarMesa(Mesa* mesas, int indiceMesa){
  mesas[indiceMesa].comenzales = 0;
}

void *cocinero(void* argumento) {
  const char** ptr = ( const char**) argumento;
  int preparados = 0;
  while (!terminarCocina) {
    sleep(1);
    sem_wait(&mostradorVacio);
      if (terminarCocina) break;
      sem_wait(&mutex_platos);
        platos++;
        preparados++;
        sem_wait(&mutex_print);
        printf("%s preparo %d platos en total. Ahora hay: %d\n", *ptr, preparados, platos);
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
  const char* nombreCocineroReponedor[CANT_COCINERO_REPONEDOR] = {"Ramon S."};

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
