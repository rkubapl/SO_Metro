#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "common.h"
#include "config.h"
#include "ipc.h"

static int driver_dispatcher_queue_id = -1;
static int dispatcher_driver_queue_id = -1;
static int direction_sem_id = -1;

int main(void) {
    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());
    init_logger("MASYZNISTA");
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

        // TODO: obsluga wsiadajacych pasazerow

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
