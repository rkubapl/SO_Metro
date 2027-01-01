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