#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "common.h"
#include "ipc.h"

typedef enum {
    GM_TEST = 1
} GuardianMessage;

static int ticket_request_queue_id = -1;
static int ticket_response_queue_id = -1;
static int direction_sem_id = -1;
static int train_at_station_sem_id = -1;
static int train_queue_1 = -1;
static int train_queue_2 = -1;
static int train_queue_3 = -1;
static int train_response_queue = -1;

static int request_ticket(int pid, int is_vip, int direction) {
    TicketRequest request = {
        .mtype = is_vip ? TICKET_VIP : TICKET_NORMAL,
        .passenger_id = pid,
        .direction = direction
    };
    
    if (send_message(ticket_request_queue_id, &request, sizeof(request) - sizeof(request.mtype)) == -1) {
        save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka REQUEST_TICKET_QUEUE");
        return -1;
    }

    if(is_vip) { //Jeśli VIP to nie oczekuje na uzyskanie biletu, tylko informuje kase
        return 0;    
    }

    //Oczekiwanie na odpowiedź i uzyskanie numeru biletu
    TicketResponse response;

    if (receive_message(ticket_response_queue_id, &response, sizeof(response) - sizeof(response.mtype), pid) == -1) {
        save_log(LOG_ERROR, "Blad odczytu komunikatu z kolejki RESPONSE_TICKET_QUEUE");
        return -1;
    }

    return response.ticket_id;
}

int main(int argc, char* argv[]) {
    init_logger("PASAZER");

    int age, is_vip, direction, has_bike, child_age;

    if (argc != 6) {
        printf("Przykladowe uzycie: ./bin/pasazer <wiek> <czy_vip> <kierunek> <czy_ma_rower> <wiek_dziecka>\n"
                "wiek: wartosc liczbowa od 1 do 100\n"
                "czy_vip: 0 - nie vip, 1 - vip\n" //Założenie: cała rodzina jest VIP
                "kierunek: 0 - kierunek A, 1 - kierunek B\n"
                "czy_ma_rower: 0 - bez roweru, 1 - ma rower\n"
                "wiek_dziecka - wiek dziecka od 0 do 7 lub -1 jesli pasazer nie ma dziecka");
        exit(EXIT_FAILURE);
    }

    if (parse_int(argv[1], &age) == -1 || !(age >= 0 && age <= 100)) {
        save_log(LOG_ERROR, "Niepoprawna wartość parametru wiek");
        exit(EXIT_FAILURE);
    }

    if (parse_int(argv[2], &is_vip) == -1 || !(is_vip == 0 || is_vip == 1)) {
        save_log(LOG_ERROR, "Niepoprawna wartość parametru czy_vip");
        exit(EXIT_FAILURE);
    }

    if (parse_int(argv[3], &direction) == -1 || !(direction == 0 || direction == 1)) {
        save_log(LOG_ERROR, "Niepoprawna wartość parametru direction");
        exit(EXIT_FAILURE);
    }

    if (parse_int(argv[4], &has_bike) == -1 || !(has_bike == 0 || has_bike == 1)) {
        save_log(LOG_ERROR, "Niepoprawna wartość parametru czy_ma_rower");
        exit(EXIT_FAILURE);
    }

    if (parse_int(argv[5], &child_age) == -1 || !(child_age >= -1 && child_age <= 8)) {
        save_log(LOG_ERROR, "Niepoprawna wartość parametru wiek_dziecka");
        exit(EXIT_FAILURE);
    }

    if (child_age != -1 && (age < 18 || has_bike)) {
        save_log(LOG_ERROR, "Opiekun musi byc pelnoletni i nie moze miec roweru");
        exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Powstal pasazer: wiek=%d, vip=%d, kierunek=%c, czy_ma_rower=%d, wiek_dziecka=%d",
        age, is_vip, direction ? 'B' : 'A', has_bike, child_age);

    int fd[2];
    pid_t child_pid = -1;

    if (child_age != -1) {
        if (pipe(fd) == -1) {
            perror("pipe");
            save_log(LOG_ERROR, "Blad utworzenia potoku");
            exit(EXIT_FAILURE);
        }

        child_pid = fork();
        if (child_pid == -1) {
            perror("fork");
            save_log(LOG_ERROR, "Blad uruchomienia procesu potomnego");
            exit(EXIT_FAILURE);
        }

        if (child_pid == 0) {
            close(fd[1]);

            GuardianMessage message;
            ssize_t bytes = read(fd[0], &message, sizeof(message));

            if (bytes == -1) {
                perror("read");
                save_log(LOG_ERROR, "Blad odbioru wiadomosci przez potok");
            } else if (bytes == 0) {
                save_log(LOG_DEBUG, "Opiekun zamknal potok");
            } else if (bytes == sizeof(message)) {
                save_log(LOG_INFO, "Odebrano wiadomosc: %d", (int)message);
            }

            //TODO: przez wiadomosci przez potok dziecko ma wykonywac polecenia opiekuna

            close(fd[0]);
            return EXIT_SUCCESS;
        }

        if (child_pid > 0) close(fd[0]);
    }

    ticket_request_queue_id = get_message_queue(TICKET_REQUEST_QUEUE_KEY);

    if (ticket_request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki do kasy biletowej (TICKET_REQUEST_QUEUE)");
        exit(EXIT_FAILURE);
    }

    ticket_response_queue_id = get_message_queue(TICKET_RESPONSE_QUEUE_KEY);

    if (ticket_response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki zwrotnej do kasy biletowej (TICKET_RESPONSE_QUEUE)");
        exit(EXIT_FAILURE);
    }

    //Prośba o wydanie biletu dla siebie
    if(is_vip) {
        save_log(LOG_INFO, "Informuje kase o wejsciu pasazera VIP");
    } else {
        save_log(LOG_INFO, "Wysylam prosbe do kasy o wydanie biletu dla siebie");
    }

    int ticket_id = request_ticket(getpid(), is_vip, direction);

    if (ticket_id == 0 && is_vip) {
        save_log(LOG_INFO, "Poinformowano kase o wejsciu pasazera VIP");
    } else if (ticket_id > 0 && !is_vip) {
        save_log(LOG_INFO, "Otrzymano bilet o numerze %d dla siebie", ticket_id);
    } else {
        save_log(LOG_ERROR, "Blad kupna biletu dla siebie lub nieoczekiwana odpowiedz od kasy");
        exit(EXIT_FAILURE);
    }

    int child_ticket_id = -1;

    if (child_age != -1) {
        GuardianMessage test_message = GM_TEST;
        write(fd[1], &test_message, sizeof(test_message));

        if(is_vip) {
            save_log(LOG_INFO, "Informuje kase o wejsciu dziecka pasazera VIP");
        } else {
            save_log(LOG_INFO, "Wysylam prosbe do kasy o wydanie biletu dla dziecka");
        }

        child_ticket_id = request_ticket(child_pid, is_vip, direction);

        if (child_ticket_id == 0 && is_vip) {
            save_log(LOG_INFO, "Poinformowano kase o wejsciu dziecka pasazera VIP");
        } else if (child_ticket_id > 0 && !is_vip) {
            save_log(LOG_INFO, "Otrzymano bilet o numerze %d dla dziecka", child_ticket_id);
        } else {
            save_log(LOG_ERROR, "Blad kupna biletu dla dziecka lub nieoczekiwana odpowiedz od kasy");
            exit(EXIT_FAILURE);
        }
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

    while (1) {
        save_log(LOG_INFO, "Oczekuje na ogloszenie o pociagu w kierunku %c", direction == DIRECTION_A ? 'A' : 'B');

        if (semaphore_wait_zero(direction_sem_id, direction) == -1) {
            save_log(LOG_ERROR, "Blad semafor ze zbioru DIRECTION_SEM");
            exit(EXIT_FAILURE);
        }

        save_log(LOG_INFO, "Odebrano ogloszenie o pociagu jadacym w kierunku %c", direction == DIRECTION_A ? 'A' : 'B');

        int queue_id;

        if (has_bike) {
            queue_id = train_queue_3;
        } else {
            int length_1 = get_queue_length(train_queue_1);
            int length_2 = get_queue_length(train_queue_2);

            if (length_1 == -1 || length_2 == -1) {
                save_log(LOG_ERROR, "Blad pobrania dlugosci kolejki");
                exit(EXIT_FAILURE);
            }

            queue_id = length_1 <= length_2 ? train_queue_1 : train_queue_2;
        }

        BoardingRequest boarding_request = {
            .mtype = is_vip ? PRIORITY_VIP : PRIORITY_NORMAL,
            .passenger_pid = getpid(),
            .ticket_id = ticket_id,
            .child_pid = child_pid,
            .child_ticket_id = child_ticket_id
        };

        if (send_message(queue_id, &boarding_request, sizeof(boarding_request) - sizeof(boarding_request.mtype)) == -1) {
            save_log(LOG_ERROR, "Nie udalo sie wyslac komunikatu.");
            exit(EXIT_FAILURE);
        }

        save_log(LOG_INFO, "Ustawiono sie do kolejki nr. %d", has_bike ? 3 : queue_id == train_queue_2 ? 2 : 1);

        BoardingResponse boarding_response;

        if (receive_message(train_response_queue, &boarding_response, sizeof(boarding_response) - sizeof(boarding_response.mtype), getpid()) == -1) {
            save_log(LOG_ERROR, "Nie udalo sie odebrac komunikatu.");
            exit(EXIT_FAILURE);
        }

        if (boarding_response.boarding_response_type == BOARDING_ALLOWED) {
            save_log(LOG_INFO, "Wsiadam do pociagu");
            break;
        }

        if (boarding_response.boarding_response_type != BOARDING_DENIED) {
            save_log(LOG_ERROR, "Nieznana odpowiedz na probe wejscia do pociagu");
            exit(EXIT_FAILURE);
        }

        save_log(LOG_INFO, "Odmowiono mi wejscia. Czekam na odjazd pociagu");
        if (semaphore_wait_zero(train_at_station_sem_id, 0) == -1) {
            save_log(LOG_ERROR, "Blad oczekiwania na odjazd pociagu");
            exit(EXIT_FAILURE);
        }
    }

    return 0;
}
