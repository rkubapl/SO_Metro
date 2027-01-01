#ifndef IPC_H
#define IPC_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#ifdef _SEM_SEMUN_UNDEFINED
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
};
#endif

int create_message_queue(key_t key);
int get_message_queue(key_t key);
int remove_message_queue(int msqid);
int send_message(int msqid, const void *msgp, size_t msgsz);
int receive_message(int msqid, void *msgp, size_t msgsz, long msgtyp);
int receive_message_nowait(int msqid, void *msgp, size_t msgsz, long msgtyp);
int get_queue_length(int msqid);

int create_semaphore_set(key_t key, int count);
int get_semaphore_set(key_t key);
int set_semaphore_value(int sem_id, int index, int value);
int semaphore_wait_zero(int sem_id, int index);
int semaphore_increment(int sem_id, int index);
int semaphore_decrement(int sem_id, int index);
int remove_semaphore_set(int sem_id);
#endif
