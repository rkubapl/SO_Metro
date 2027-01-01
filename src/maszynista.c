#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

#include "common.h"
#include "config.h"
#include "ipc.h"

static int passenger_seats_left = 0;
static int bike_seats_left = 0;

static int train_queue_1 = -1;
static int train_queue_2 = -1;
static int train_queue_3 = -1;
static int driver_dispatcher_queue_id = -1;
static int dispatcher_driver_queue_id = -1;
static int direction_sem_id = -1;
static int train_at_station_sem_id = -1;
static int train_response_queue = -1;

static pthread_mutex_t train_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int door_id;
    int queue_id;
    int is_bike_door;
} DoorArgs;

static void send_boarding_response(pid_t passenger_pid, BoardingResponseType type) {
    BoardingResponse response = {
        .mtype = passenger_pid,
        .boarding_response_type = type
    };

    if (send_message(train_response_queue, &response, sizeof(response) - sizeof(response.mtype)) == -1) {
        save_log(LOG_ERROR, "Blad wyslania odpowiedzi pasazerowi %d", passenger_pid);
        exit(EXIT_FAILURE);
    }
}

void *handle_door(void *arg) {
    DoorArgs *args = arg;

    save_log(LOG_INFO, "Uruchomiono watek drzwi %d", args->door_id);

    while (1) {
        BoardingRequest request;

        if (receive_message(args->queue_id, &request,sizeof(request) - sizeof(request.mtype), -PRIORITY_NORMAL) == -1) {
            save_log(LOG_ERROR, "Blad odbioru komunikatu");
            return NULL;
        }

        // Jeśli pociąg ma odjechać, maszynista przekazuje informacje czekającym pasażerom odmowę wstępu
        if (request.mtype == STOP_BOARDING) {
            while (1) {
                int res = receive_message_nowait(args->queue_id, &request,sizeof(request) - sizeof(request.mtype), 0);

                if (res == -1) {
                    save_log(LOG_ERROR, "Blad odbioru komunikatu");
                    return NULL;
                }
                if (res == 0) break; //Brak komunikatow do przetworzenia
                if (request.mtype == STOP_BOARDING) continue;

                send_boarding_response(request.passenger_pid, BOARDING_DENIED);
                save_log(LOG_INFO, "[DRZWI %d] Odmowiono wejscia pasazerowi %d przed odjazdem",
                         args->door_id, request.passenger_pid);
            }
            break;
        }

        BoardingResponseType response_type = BOARDING_DENIED;

        int required_seats = request.child_pid != -1 ? 2 : 1;

        pthread_mutex_lock(&train_mutex);
        if (passenger_seats_left >= required_seats && (!args->is_bike_door || bike_seats_left > 0)) {
            if (args->is_bike_door) bike_seats_left--;
            passenger_seats_left -= required_seats;
            response_type = BOARDING_ALLOWED;
        }
        pthread_mutex_unlock(&train_mutex);

        send_boarding_response(request.passenger_pid, response_type);
        save_log(LOG_INFO, "[DRZWI %d] Obsluzono pasazera nr %d i odeslano odpowiedz %s",
                 args->door_id, request.passenger_pid, response_type == BOARDING_ALLOWED ? "wsiadaj" : "odmowa");

        // TODO: Rezerwacja miejsca i obsluga pasazera
    }

    save_log(LOG_INFO, "Koniec watku drzwi %d", args->door_id);

    return NULL;
}

int main(void) {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
    init_logger("MASZYNISTA");
    save_log(LOG_INFO, "Maszynista zostal uruchomiony");

    //todo: odbierać ID kolejek i semaforów przez argumenty programu? albo jakies funkcje do tego aby usunac powtarzalny kod?
    driver_dispatcher_queue_id = get_message_queue(DRIVER_DISPATCHER_QUEUE_KEY);

    if (driver_dispatcher_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki zapytan o pozwolenie wjazdu pociagow (DRIVER_DISPATCHER_QUEUE)");
        exit(EXIT_FAILURE);
    }

    dispatcher_driver_queue_id = get_message_queue(DISPATCHER_DRIVER_QUEUE_KEY);

    if (dispatcher_driver_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zwrotnej kolejki o pozwolenie wjazdu pociagow (DISPATCHER_DRIVER_QUEUE)");
        exit(EXIT_FAILURE);
    }

    direction_sem_id = get_semaphore_set(DIRECTION_SEM_KEY);

    if (direction_sem_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zbioru semaforow od oglaszania kierunku jazdy pociagu (DIRECTION_SEM)");
        exit(EXIT_FAILURE);
    }

    train_at_station_sem_id = get_semaphore_set(TRAIN_AT_STATION_SEM_KEY);
    if (train_at_station_sem_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do semafora TRAIN_AT_STATION_SEM");
        exit(EXIT_FAILURE);
    }

    Direction direction = rand() % 2;

    while (1) {
        // Wysyłanie zapytania o pozwolenie na wjazd na peron
        DriverDispatcherMessage driver_message = {
            .mtype = TRAIN_READY,
            .direction = direction,
            .train_pid = getpid(),
        };

        save_log(LOG_INFO, "Wysylanie zapytania o pozwolenie o wjazd na peron. Pociag w kierunku %c", direction == DIRECTION_A ? 'A' : 'B');

        if (send_message(driver_dispatcher_queue_id, &driver_message,sizeof(driver_message) - sizeof(driver_message.mtype)) == -1) {
            save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka DRIVER_DISPATCHER_QUEUE");
            exit(EXIT_FAILURE);
        }
        save_log(LOG_DEBUG, "Wyslano zapytanie o pozwolenie o wjazd na peron");

        // Oczekiwanie na odpowiedz od zawiadowcy
        save_log(LOG_INFO, "Oczekiwanie na odpowiedz od zawiadowcy...");
        DispatcherDriverMessage dispatcher_message;

        if (receive_message(dispatcher_driver_queue_id, &dispatcher_message,sizeof(dispatcher_message) - sizeof(dispatcher_message.mtype), getpid()) == -1) {
            save_log(LOG_ERROR, "Blad odbioru komunikatu kolejka DISPATCHER_DRIVER_QUEUE");
            exit(EXIT_FAILURE);
        }

        save_log(LOG_INFO, "Otrzymano pozwolenie na wjazd. Numer podrozy: %d", dispatcher_message.trip_id);
        if (set_semaphore_value(train_at_station_sem_id, 0, 1) == -1) {
            save_log(LOG_ERROR, "Blad ustawienia postoju w TRAIN_AT_STATION_SEM");
            exit(EXIT_FAILURE);
        }

        passenger_seats_left = TRAIN_SEATS;
        bike_seats_left = TRAIN_BIKES;

        train_queue_1 = get_message_queue(TRAIN_QUEUE_1_KEY);

        if (train_queue_1 == -1) {
            save_log(LOG_ERROR, "Blad dostepu do kolejki TRAIN_QUEUE_1");
            exit(EXIT_FAILURE);
        }

        train_queue_2 = get_message_queue(TRAIN_QUEUE_2_KEY);

        if (train_queue_2 == -1) {
            save_log(LOG_ERROR, "Blad dostepu do kolejki TRAIN_QUEUE_2");
            exit(EXIT_FAILURE);
        }

        train_queue_3 = get_message_queue(TRAIN_QUEUE_3_KEY);

        if (train_queue_3 == -1) {
            save_log(LOG_ERROR, "Blad dostepu do kolejki TRAIN_QUEUE_3");
            exit(EXIT_FAILURE);
        }

        train_response_queue = get_message_queue(TRAIN_QUEUE_RESPONSE_KEY);

        if (train_response_queue == -1) {
            save_log(LOG_ERROR, "Blad dostepu TRAIN_QUEUE_RESPONSE ");
            exit(EXIT_FAILURE);
        }

        pthread_t threads[3];

        DoorArgs doors[3] = {
            {1, train_queue_1, 0},
            {2, train_queue_2, 0},
            {3, train_queue_3, 1}
        };

        for (int i = 0; i < 3; i++) {
            int result = pthread_create(&threads[i], NULL, handle_door, &doors[i]);

            if (result != 0) {
                save_log(LOG_ERROR, "Blad utworzenia watku: %s", strerror(result));
                exit(EXIT_FAILURE);
            }
        }

        // Oczekiwanie przez ilosc sekund na odjazd
        struct timespec ts = {
            .tv_sec = TRAIN_DEPARTURES_AFTER_S,
            .tv_nsec = 0
        };

        if (nanosleep(&ts, &ts) == -1) {
            perror("nanosleep");
            exit(EXIT_FAILURE);
        }

        // Zablokowanie mozliwosci wsiadania przez pasazerow
        if (semaphore_increment(direction_sem_id, direction) == -1) {
            save_log(LOG_ERROR, "Blad podniesienia semafora %d ze zbioru DIRECTION_SEM", driver_message.direction);
            exit(EXIT_FAILURE);
        }

        BoardingRequest stop = {
            .mtype = STOP_BOARDING
        };

        for (int i = 0; i < 3; i++) {
            if (send_message(doors[i].queue_id, &stop,sizeof(stop) - sizeof(stop.mtype)) == -1) {
                save_log(LOG_ERROR, "Blad wyslania STOP_BOARDING");
                exit(EXIT_FAILURE);
            }
        }

        for (int i = 0; i < 3; i++) {
            pthread_join(threads[i], NULL);
        }

        if (set_semaphore_value(train_at_station_sem_id, 0, 0) == -1) {
            save_log(LOG_ERROR, "Blad ustawienia odjazdu w TRAIN_AT_STATION_SEM");
            exit(EXIT_FAILURE);
        }

        // Wysylanie informacji o odjezdzie
        driver_message.mtype = TRAIN_DEPARTED;

        save_log(LOG_DEBUG, "Wysylam komunikat o odjezdzie pociagu");

        if (send_message(driver_dispatcher_queue_id, &driver_message, sizeof(driver_message) - sizeof(driver_message.mtype)) == -1) {
            save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka DRIVER_DISPATCHER_QUEUE");
            exit(EXIT_FAILURE);
        }

        // Symulowanie jazdy pociagiem
        int travel_time_s = direction == DIRECTION_A
            ? random_range(TRAIN_TRAVEL_A_MIN_S, TRAIN_TRAVEL_A_MAX_S)
            : random_range(TRAIN_TRAVEL_B_MIN_S, TRAIN_TRAVEL_B_MAX_S);
        save_log(LOG_INFO, "Pociag odjechal w kierunku %c. Czas przejazdu: %d s.",
                 direction == DIRECTION_A ? 'A' : 'B', travel_time_s);

        struct timespec travel_delay = {
            .tv_sec = travel_time_s,
            .tv_nsec = 0
        };

        if (nanosleep(&travel_delay, &travel_delay) == -1) {
            perror("nanosleep");
            exit(EXIT_FAILURE);
        }

        direction = direction == DIRECTION_A ? DIRECTION_B : DIRECTION_A;

        //TODO: poinformowac pasazerow ze pociag dojechal do celu
        //TODO: pociag wraca na stacje
    }

    return 0;
}
