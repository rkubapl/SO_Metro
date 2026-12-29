#ifndef CONFIG_H
#define CONFIG_H

#define TRAINS_NUM 20 //liczba pociągów
#define TRAIN_SEATS 5 //liczba miejsc siedzących
#define TRAIN_BIKES 3 //liczba stojaków na rowery w pociągu
#define PASSENGER_VIP_PERMILLE 5 //promil pasazerow VIP
#define PASSENGER_BIKE_PERCENT 20 //procent pasazerow z rowerami
#define PASSENGER_FAMILY_PERCENT 10 //procent rodzin (dzieci z opiekunem)

#define PASSENGER_MIN_INTERVAL_MS 200 //minimalny odstęp czasowy między pojawieniem się kolejnego pasażera (w milisekundach)
#define PASSENGER_MAX_INTERVAL_MS 1000 //maksymalny odstęp czasowy między pojawieniem się kolejnego pasażera (w milisekundach)

#define MAX_ACTIVE_PASSENGERS 100

#endif