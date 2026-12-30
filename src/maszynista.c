#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "common.h"
#include "ipc.h"

static int train_entry_request_queue_id = -1;
static int train_entry_response_queue_id = -1;
static int direction_sem_id = -1;

int main(void) {
    srand(time(NULL));
    init_logger("MASYZNISTA");
    save_log(LOG_INFO, "Maszynista zostal uruchomiony");

    //todo: odbierać ID kolejek i semaforów przez argumenty programu? albo jakies funkcje do tego aby usunac powtarzalny kod?
    train_entry_request_queue_id = get_message_queue(TRAIN_ENTRY_REQUEST_QUEUE_KEY);

    if (train_entry_request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki zapytan o pozwolenie wjazdu pociagow (TRAIN_ENTRY_REQUEST_QUEUE)");
        exit(EXIT_FAILURE);
    }

    train_entry_response_queue_id = get_message_queue(TRAIN_ENTRY_RESPONSE_QUEUE_KEY);

    if (train_entry_response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zwrotnej kolejki o pozwolenie wjazdu pociagow (TRAIN_ENTRY_RESPONSE_QUEUE)");
        exit(EXIT_FAILURE);
    }

    direction_sem_id = get_semaphore_set(DIRECTION_SEM_KEY);

    if (direction_sem_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zbioru semaforow od oglaszania kierunku jazdy pociagu (DIRECTION_SEM)");
        exit(EXIT_FAILURE);
    }

    // Wysyłanie zapytania o pozwolenie na wjazd na peron
    TrainEntryRequest train_entry_request = {
        .mtype = 1,
        .direction = rand() % 2,
        .train_pid = getpid()
    };

    if (send_message(train_entry_request_queue_id, &train_entry_request, sizeof(train_entry_request) - sizeof(train_entry_request.mtype)) == -1) {
        save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka train_entry_request_queue");
        exit(EXIT_FAILURE);
    };

    save_log(LOG_INFO, "Wyslano zapytanie o pozwolenie o wjazd na stacje. Jade w kierunku %c", train_entry_request.direction == DIRECTION_A ? 'A' : 'B');
    save_log(LOG_DEBUG, "Oczekiwanie na odpowiedz od zawiadowcy...");

    // Oczekiwanie na odpowiedz od zawiadowcy
    TrainEntryResponse train_entry_response;

    if (receive_message(train_entry_response_queue_id, &train_entry_response, sizeof(train_entry_response) - sizeof(train_entry_response.mtype), getpid()) == -1) {
        save_log(LOG_ERROR, "Blad odbioru komunikatu kolejka train_entry_response_queue");
        exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Otrzymano pozwolenie na wjazd.");

    return 0;
}
