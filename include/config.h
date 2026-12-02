#ifndef CONFIG_H
#define CONFIG_H

#define STOCK_MOSTRADOR 27
#define MESAS 33
#define CANT_COCINEROS 3
#define CANT_MOZOS 5
#define MAX_FLANES 25
#define MAX_FLANES_POR_MOZO 6
#define MAX_PLATOS_POR_MOZO 4
#define MAX_COMENZALES_POR_MESA 4
#define MIN_COMENSALES_POR_MESA 1
#define COCINERO_REPONEDOR 1

_Static_assert(MAX_COMENZALES_POR_MESA <= MAX_PLATOS_POR_MOZO, "una bandeja no alcanza para una mesa");

#endif
