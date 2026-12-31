#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "ipc.h"

static int driver_dispatcher_queue_id = -1;
static int dispatcher_driver_queue_id = -1;
static int direction_sem_id = -1;

int main(void) {
    init_logger("ZAWIADOWCA");
    save_log(LOG_INFO, "Zawiadowca zostal uruchomiony");

    //todo: odbierać ID kolejek i semaforów przez argumenty programu? albo jakies funkcje do tego aby usunac powtarzalny kod?
    direction_sem_id = get_semaphore_set(DIRECTION_SEM_KEY);

    if (direction_sem_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zbioru semaforow DIRECTION_SEM");
        exit(EXIT_FAILURE);
    }

    driver_dispatcher_queue_id = get_message_queue(DRIVER_DISPATCHER_QUEUE_KEY);

    if (driver_dispatcher_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki DRIVER_DISPATCHER_QUEUE");
        exit(EXIT_FAILURE);
    }

    dispatcher_driver_queue_id = get_message_queue(DISPATCHER_DRIVER_QUEUE_KEY);

    if (dispatcher_driver_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki DISPATCHER_DRIVER_QUEUE");
        exit(EXIT_FAILURE);
    }

    while (1) {
        // Oczekiwanie na komunikat od dowolnego maszynisty o gotowości na wjazd na peron
        DriverDispatcherMessage driver_message;

        if (receive_message(driver_dispatcher_queue_id, &driver_message,sizeof(driver_message) - sizeof(driver_message.mtype), TRAIN_READY) == -1) {
            save_log(LOG_ERROR, "Blad odczytu z kolejki DRIVER_DISPATCHER_QUEUE");
            exit(EXIT_FAILURE);
        }

        pid_t current_train_pid = driver_message.train_pid;

        save_log(LOG_INFO, "Odebrano prosbe o wjazd pociagu w kierunku %c na peron. Powiadamiam pasazerow...", driver_message.direction == DIRECTION_A ? 'A' : 'B');

        // Powiadomienie pasazerow o przyjezdzie pociagu w danym kierunku
        if (semaphore_decrement(direction_sem_id, driver_message.direction) == -1) {
            save_log(LOG_ERROR, "Blad opuszczenia semafora %d ze zbioru DIRECTION_SEM", driver_message.direction);
            exit(EXIT_FAILURE);
        }

        DispatcherDriverMessage dispatcher_message = {
            .mtype = driver_message.train_pid,
            .trip_id = 1
        };

        save_log(LOG_INFO, "Wpuszczam pociag na peron. Numer podrozy: %d", dispatcher_message.trip_id);

        // Odpowiedz do maszynisty o mozliwosci wjazdu na stacje
        if (send_message(dispatcher_driver_queue_id, &dispatcher_message,sizeof(dispatcher_message) - sizeof(dispatcher_message.mtype)) == -1) {
            save_log(LOG_ERROR, "Blad wyslania komunikatu do kolejki DISPATCHER_DRIVER_QUEUE");
            exit(EXIT_FAILURE);
        }

        // Oczekiwanie na odjazd pociagu
        if (receive_message(driver_dispatcher_queue_id, &driver_message,sizeof(driver_message) - sizeof(driver_message.mtype), TRAIN_DEPARTED) == -1) {
            save_log(LOG_ERROR, "Blad odczytu z kolejki DRIVER_DISPATCHER_QUEUE");
            exit(EXIT_FAILURE);
        }

        if (driver_message.train_pid == current_train_pid) {
            save_log(LOG_INFO, "Odebrano informacje o odjezdzie pociagu pid=%d", driver_message.train_pid);
        } else {
            save_log(LOG_ERROR, "Odebrano informacje o odjezdzie innego pociagu niz oczekiwano. oczekiwano=%d, odebrano=%d", current_train_pid, driver_message.train_pid);
            exit(EXIT_FAILURE);
        }
    }

    return 0;
}
