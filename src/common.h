#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#define IPC_PERMISSIONS 0600
#define TICKET_REQUEST_QUEUE_KEY 13792
#define TICKET_RESPONSE_QUEUE_KEY 13793
#define DIRECTION_SEM_KEY 13794
#define DRIVER_DISPATCHER_QUEUE_KEY 13776 //Driver to dispatcher queue
#define DISPATCHER_DRIVER_QUEUE_KEY 13777 //Dispatcher to driver queue
#define TRAIN_QUEUE_1_KEY 13778 //1st queue at the train stop
#define TRAIN_QUEUE_2_KEY 13779 //2nd queue at the train stop
#define TRAIN_QUEUE_3_KEY 13780 //3rd queue at the train stop (for cyclists only)
#define TRAIN_QUEUE_RESPONSE_KEY 13781 //response queue
#define TRAIN_AT_STATION_SEM_KEY 13783

#define BUFFER_SIZE 512

#define TICKET_VIP    1
#define TICKET_NORMAL 2
#define TICKET_CLOSE  3

typedef enum {
    DIRECTION_A = 0,
    DIRECTION_B = 1
} Direction;


typedef struct {
    long mtype;
    pid_t passenger_id;
    Direction direction;
} TicketRequest;

typedef struct {
    long mtype;
    int ticket_id;
} TicketResponse;

typedef enum {
    TRAIN_READY = 1,
    TRAIN_DEPARTED = 2
} TrainStatus;

typedef struct {
    long mtype;
    pid_t train_pid;
    Direction direction;
} DriverDispatcherMessage;

typedef struct {
    long mtype;
    int trip_id;
} DispatcherDriverMessage;

typedef enum {
    STOP_BOARDING = 1,
    PRIORITY_VIP = 2,
    PRIORITY_NORMAL = 3
} PassengerPriority;

typedef struct {
    long mtype; // PassengerPriority
    pid_t passenger_pid;
    pid_t child_pid; // -1 jesli brak dziecka
    int ticket_id;
    int child_ticket_id; // -1 jesli brak dziecka
} BoardingRequest;

typedef enum {
    BOARDING_DENIED = 1,
    BOARDING_ALLOWED = 2
} BoardingResponseType;

typedef struct {
    long mtype; // passenger_id
    BoardingResponseType boarding_response_type;
} BoardingResponse;

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} LogLevel;

void init_logger(const char* name);
void save_log(LogLevel level, const char *format, ...);

int random_range(int min, int max);
int parse_int(const char *str, int *result);
int terminate_process(pid_t pid);
int start_process(const char *path);
#endif
