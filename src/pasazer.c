#include <stdlib.h>
#include <unistd.h>

#include "common.h"
#include "ipc.h"

int main(void) {
    init_logger("PASAZER");

    //TODO: generować parametry pasażera: czy VIP, kierunek jazdy, czy ma rower
    //TODO: w jaki sposób obsługiwać rodzica z dzieckiem?
    
    int ticket_request_queue_id = get_message_queue(TICKET_REQUEST_QUEUE_KEY);

    if (ticket_request_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki do kasy biletowej (TICKET_REQUEST_QUEUE)");
        exit(EXIT_FAILURE);
    }

    int ticket_response_queue_id = get_message_queue(TICKET_RESPONSE_QUEUE_KEY);

    if (ticket_response_queue_id == -1) {
        save_log(LOG_ERROR, "Blad dostepu do kolejki zwrotnej do kasy biletowej (TICKET_RESPONSE_QUEUE)");
        exit(EXIT_FAILURE);
    }

    //Prośba o wydanie biletu
    save_log(LOG_INFO, "Wysylam prosbe do kasy o wydanie biletu");

    //TODO: używać wylosowanych parametrów pasażera
    TicketRequest request = {
        .mtype = TICKET_NORMAL,
        .passenger_id = getpid(),
        .direction = DIRECTION_A
    };
    
    if (send_message(ticket_request_queue_id, &request, sizeof(request) - sizeof(request.mtype)) == -1) {
        save_log(LOG_ERROR, "Blad wyslania komunikatu kolejka REQUEST_TICKET_QUEUE");
        exit(EXIT_FAILURE);
    }

    //Oczekiwanie na odpowiedź i uzyskanie numeru biletu
    TicketResponse response;

    if (receive_message(ticket_response_queue_id, &response, sizeof(response) - sizeof(response.mtype), getpid()) == -1) {
        save_log(LOG_ERROR, "Blad odczytu komunikatu z kolejki RESPONSE_TICKET_QUEUE");
        exit(EXIT_FAILURE);
    }

    save_log(LOG_INFO, "Otrzymano bilet o numerze %d", response.ticket_id);

    return 0;
}
