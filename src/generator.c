#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>

#include "config.h"
#include "common.h"

static int generate_passenger(void) {
    // Generowanie atrybutów pasażera/rodziny
    int age, has_bike, child_age = -1;
    Direction direction = rand() % 2;
    int is_vip = rand() % 1000 < PASSENGER_VIP_PERMILLE;
    int is_family = rand() % 100 < PASSENGER_FAMILY_PERCENT;

    if (is_family) {
        age = random_range(18, 100);
        child_age = random_range(0, 7);
        has_bike = 0;
    } else {
        age = random_range(8, 100);
        has_bike = rand() % 100 < PASSENGER_BIKE_PERCENT;
    }
    
    pid_t passenger_pid = fork();

    if (passenger_pid == -1) {
        perror("fork (passenger)");
        save_log(LOG_ERROR, "Blad przy uruchomieniu procesu pasazera");
        return -1;
    }

    if (passenger_pid == 0) { // Proces potomny
        char age_str[12];
        snprintf(age_str, sizeof(age_str), "%d", age);
        char child_age_str[12];
        snprintf(child_age_str, sizeof(child_age_str), "%d", child_age);

        execl("./bin/pasazer", "pasazer",
            age_str,
            is_vip ? "1" : "0",
            direction == DIRECTION_A ? "0" : "1",
            has_bike ? "1" : "0",
            child_age_str,
            (char *)NULL);

        perror("execl (pasazer)");
        _exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Utworzono proces potomny pid=%d", passenger_pid);
    return 0;
}

static int wait_for_passenger_slot(int *active_passengers) {
    while (*active_passengers >= MAX_ACTIVE_PASSENGERS) {
        pid_t pid = wait(NULL);

        if (pid > 0) {
            (*active_passengers)--;
            continue;
        }

        if (errno == EINTR) {
            continue;
        }

        perror("wait");
        return -1;
    }

    return 0;
}

int main(void) {
    int status = EXIT_SUCCESS;

    srand(time(NULL));
    init_logger("GENERATOR");
    
    int active_passengers = 0;

    while (1) {
        // Jeśli jest za dużo aktywnych procesów, program czeka na zakończenie procesu/procesów
        if (wait_for_passenger_slot(&active_passengers) == -1) {
            status = EXIT_FAILURE;
            break;
        }

        //Generowanie pasażera
        if (generate_passenger() == -1) {
            status = EXIT_FAILURE;
            break;
        }

        active_passengers++;
        
        // Oczekiwanie przez losowy czas
        int interval = random_range(PASSENGER_MIN_INTERVAL_MS, PASSENGER_MAX_INTERVAL_MS);

        struct timespec ts = {
            .tv_sec = interval / 1000,
            .tv_nsec = (interval % 1000) * 1000000L
        };

        if (nanosleep(&ts, &ts) == -1) {
            perror("nanosleep");
            status = EXIT_FAILURE;
            break;
        }

        // Sprzątanie zakończonych procesów pasażerów
        while (waitpid(-1, NULL, WNOHANG) > 0) {
            active_passengers--;
        }
    }

    //Oczekiwanie na zakończenie procesów potomnych
    while (1) {
        pid_t pid = wait(NULL);

        if (pid > 0) continue;
        if (errno == ECHILD) break; // brak procesów potomnych

        perror("wait");
        return EXIT_FAILURE;
    }

    return status;
}