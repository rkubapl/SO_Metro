#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "ipc.h"

static int train_entry_request_queue_id = -1;
static int train_entry_response_queue_id = -1;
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

    train_entry_request_queue_id = get_message_queue(TRAIN_ENTRY_REQUEST_QUEUE_KEY);

    if (train_entry_request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zbioru semaforow TRAIN_ENTRY_REQUEST_QUEUE");
        exit(EXIT_FAILURE);
    }

    train_entry_response_queue_id = get_message_queue(TRAIN_ENTRY_RESPONSE_QUEUE_KEY);

    if (train_entry_response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki TRAIN_ENTRY_RESPONSE_QUEUE");
        exit(EXIT_FAILURE);
    }

    // Oczekiwanie na komunikat od dowolnego maszynisty o gotowości na wjazd na peron
    TrainEntryRequest train_entry_request;

    if (receive_message(train_entry_request_queue_id, &train_entry_request, sizeof(train_entry_request) - sizeof(train_entry_request.mtype), 1) == -1) {
        save_log(LOG_ERROR, "Blad odczytu z kolejki TRAIN_ENTRY_REQUEST_QUEUE");
        exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Odebrano prosbe o wjazd pociagu w kierunku %c na peron. Powiadamiam pasazerow...", train_entry_request.direction == DIRECTION_A ? 'A' : 'B');

    // Powiadomienie pasazerow o przyjezdzie pociagu w danym kierunku
    if (semaphore_decrement(direction_sem_id, train_entry_request.direction) == -1) {
        save_log(LOG_ERROR, "Blad opuszczenia semafora %d ze zbioru DIRECTION_SEM", train_entry_request.direction);
        exit(EXIT_FAILURE);
    }

    TrainEntryResponse train_entry_response = {
        .mtype =  train_entry_request.train_pid,
        .trip_id = 1
    };

    save_log(LOG_INFO, "Wpuszczam pociag na peron. Numer podrozy: %d", train_entry_response.trip_id);

    // Odpowiedz do maszynisty o mozliwosci wjazdu na stacje
    if (send_message(train_entry_response_queue_id, &train_entry_response, sizeof(train_entry_response) - sizeof(train_entry_response.mtype)) == -1) {
        save_log(LOG_ERROR, "Blad wyslania komunikatu do kolejki TRAIN_ENTRY_RESPONSE");
        exit(EXIT_FAILURE);
    }

    return 0;
}
