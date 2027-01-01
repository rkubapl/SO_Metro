#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>

#include "common.h"
#include "config.h"
#include "ipc.h"

static int ticket_request_queue_id = -1;
static int ticket_response_queue_id = -1;
static int direction_sem_id = -1;
static int driver_dispatcher_queue_id = -1;
static int dispatcher_driver_queue_id = -1;

static pid_t cashier_pid = -1;
static pid_t dispatcher_pid = -1;
static pid_t driver_pids[TRAINS_NUM];

static int cleanup(void);

static int terminate_processes(void) {
    terminate_process(cashier_pid);
    terminate_process(dispatcher_pid);

    for (int i = 0; i < TRAINS_NUM; i++)
        terminate_process(driver_pids[i]);

    return 0;
}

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

    cashier_pid = start_process("./bin/kasa");
    if (cashier_pid == -1) {
        save_log(LOG_ERROR, "Blad utworzenia procesu kasy");
        cleanup();
        exit(EXIT_FAILURE);
    }

    dispatcher_pid = start_process("./bin/zawiadowca");
    if (dispatcher_pid == -1) {
        save_log(LOG_ERROR, "Blad utworzenia procesu zawiadowcy");
        cleanup();
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < TRAINS_NUM; i++) {
        driver_pids[i] = start_process("./bin/maszynista");

        if (driver_pids[i] == -1) {
            save_log(LOG_ERROR, "Blad utworzenia procesu maszynisty %d", i);
            cleanup();
            exit(EXIT_FAILURE);
        }
    }

    /*  TODO: zrobic zbieranie procesow potomnych i jesli to jest maszynista to na kolejke
        DRIVER_DISPATCHER_QUEUE wysylany jest komunikat o awarii pociagu. Dorobic status pociagu w tej kolejce
    */

    printf("Uruchom generator lub pasazerow. Nacisnij Enter, aby zakonczyc test.");
    getchar();

    return cleanup();
}

static int cleanup(void) {
    terminate_processes();
    while (waitpid(-1, NULL, 0) > 0 || errno == EINTR) {}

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
