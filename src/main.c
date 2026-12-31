#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "ipc.h"

static int ticket_request_queue_id = -1;
static int ticket_response_queue_id = -1;
static int direction_sem_id = -1;
static int driver_dispatcher_queue_id = -1;
static int dispatcher_driver_queue_id = -1;

static int cleanup(void);

int main(void) {
    init_logger("MAIN");

    //TODO: potencjalny refactor tworzenia i usuwania zasobow jesli bedzie ich sporo?

    ticket_request_queue_id = create_message_queue(TICKET_REQUEST_QUEUE_KEY);
    
    if (ticket_request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad utworzenia kolejki kasy biletowej (TICKET_REQUEST_QUEUE)");
        cleanup();
        exit(EXIT_FAILURE);
    }

    ticket_response_queue_id = create_message_queue(TICKET_RESPONSE_QUEUE_KEY);
    
    if (ticket_response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad utworzenia zwrotnej kolejki kasy biletowej (TICKET_RESPONSE_QUEUE)");
        cleanup();
        exit(EXIT_FAILURE);
    }

    direction_sem_id = create_semaphore_set(DIRECTION_SEM_KEY, 2);

    if (direction_sem_id == -1) {
        save_log(LOG_ERROR, "Blad utworzenia zbioru semaforow zbioru semaforow od oglaszania kierunku jazdy pociagu (DIRECTION_SEM)");
        cleanup();
        exit(EXIT_FAILURE);
    }

    if (set_semaphore_value(direction_sem_id, DIRECTION_A, 1) == -1 || set_semaphore_value(direction_sem_id, DIRECTION_B, 1) == -1) {
        save_log(LOG_ERROR, "Blad ustawienia domyslnych wartosci zbioru semaforow zbioru semaforow od oglaszania kierunku jazdy pociagu (DIRECTION_SEM)");
        cleanup();
        exit(EXIT_FAILURE);
    }

    driver_dispatcher_queue_id = create_message_queue(DRIVER_DISPATCHER_QUEUE_KEY);

    if (driver_dispatcher_queue_id == -1) {
        save_log(LOG_ERROR, "Blad utworzenia kolejki DRIVER_DISPATCHER_QUEUE");
        cleanup();
        exit(EXIT_FAILURE);
    }

    dispatcher_driver_queue_id = create_message_queue(DISPATCHER_DRIVER_QUEUE_KEY);

    if (dispatcher_driver_queue_id == -1) {
        save_log(LOG_ERROR, "Blad utworzenia kolejki DISPATCHER_DRIVER_QUEUE");
        cleanup();
        exit(EXIT_FAILURE);
    }

    //TODO: uruchamiac programy zawiadowcy, kasy i N maszynistów.
    //TODO: ctl+C usuwa zasoby systemowe

    printf("Utworzono kolejki i semafory. Prosze uruchomic programy kasy i pasazerow, a po zakonczeniu testow nacisnac enter aby usunac kolejki i zakonczyc program.");
    getchar();

    return cleanup();
}

static int cleanup(void) {
    int status = EXIT_SUCCESS;

    if(ticket_request_queue_id != -1 && remove_message_queue(ticket_request_queue_id) == -1) {
        save_log(LOG_ERROR, "Blad usuniecia kolejki kasy biletowej (TICKET_REQUEST_QUEUE)");
        status = EXIT_FAILURE;
    }

    if(ticket_response_queue_id != -1 && remove_message_queue(ticket_response_queue_id) == -1) {
        save_log(LOG_ERROR, "Blad usuniecia zwrotnej kolejki kasy biletowej (TICKET_RESPONSE_QUEUE)");
        status = EXIT_FAILURE;
    }

    if(direction_sem_id != -1 && remove_semaphore_set(direction_sem_id) == -1) {
        save_log(LOG_ERROR, "Blad usuniecia zbioru semaforow do ogloszenia kierunku pociagu (DIRECTION_SEM)");
        status = EXIT_FAILURE;
    }

    if(driver_dispatcher_queue_id != -1 && remove_message_queue(driver_dispatcher_queue_id) == -1) {
        save_log(LOG_ERROR, "Blad usuniecia kolejki DRIVER_DISPATCHER_QUEUE");
        status = EXIT_FAILURE;
    }

    if(dispatcher_driver_queue_id != -1 && remove_message_queue(dispatcher_driver_queue_id) == -1) {
        save_log(LOG_ERROR, "Blad usuniecia kolejki DISPATCHER_DRIVER_QUEUE");
        status = EXIT_FAILURE;
    }


    return status;
}
