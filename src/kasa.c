#include <stdlib.h>

#include "common.h"
#include "ipc.h"

int main(void) {
    init_logger("KASA");
    save_log(LOG_INFO, "Proces kasy startuje...");

    int request_queue_id = get_message_queue(TICKET_REQUEST_QUEUE_KEY);

    if (request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki do kasy biletowe (TICKET_REQUEST_QUEUE)");
        exit(EXIT_FAILURE);
    }

    int response_queue_id = get_message_queue(TICKET_RESPONSE_QUEUE_KEY);

    if (response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki zwrotnej do kasy biletowej (TICKET_RESPONSE_QUEUE)");
        exit(EXIT_FAILURE);
    }

    int next_ticket_id = 1;

    while (1) {
        save_log(LOG_DEBUG, "Kasa oczekuje na pasazera...");

        TicketRequest request;

        if (receive_message(request_queue_id, &request, sizeof(request) - sizeof(request.mtype), 0) == -1) {
            save_log(LOG_ERROR, "Blad odczytu komunikatu z kolejki TICKET_REQUEST_QUEUE");
            exit(EXIT_FAILURE);
        }

        //Zamknięcie kasy
        if (request.mtype == TICKET_CLOSE) {
            save_log(LOG_INFO, "Otrzymano polecenie zamkniecia kasy");
            break;
        }

        //Rejestracja pasażera VIP
        if (request.mtype == TICKET_VIP) {
            save_log(LOG_INFO, "Zarejestrowano wejscie pasazera VIP o PID: %d", request.passenger_id);
            continue;
        }

        //Sprzedaż biletu
        save_log(LOG_INFO, "Przetwarzanie prosby o wydanie biletu pasazera o PID: %d", request.passenger_id);

        //Poinformowanie pasazera o numerze biletu
        TicketResponse response = {
            .mtype = request.passenger_id,
            .ticket_id = next_ticket_id++
        };

        if (send_message(response_queue_id, &response, sizeof(response.ticket_id)) == -1) {
            save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka TICKET_RESPONSE_QUEUE");
            exit(EXIT_FAILURE);
        }

        save_log(LOG_INFO, "Wydano bilet o numerze %d pasazerowi o PID: %d", response.ticket_id, request.passenger_id);
    }

    save_log(LOG_INFO, "Proces kasy zakonczyl prace");
    return 0;
}
