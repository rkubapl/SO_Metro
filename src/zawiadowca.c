#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "ipc.h"

static int direction_sem_id = -1;

int main(void) {
    init_logger("ZAWIADOWCA");

    direction_sem_id = get_semaphore_set(DIRECTION_SEM_KEY);

    if (direction_sem_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do zbioru semaforow od oglaszania kierunku jazdy pociagu (DIRECTION_SEM)");
        exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Wysylam testowe ogloszenie o przyjezdzie pociagu w kierunku A");
    semaphore_decrement(direction_sem_id, DIRECTION_A);

    return 0;
}
