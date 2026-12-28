#ifndef IPC_H
#define IPC_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>

int create_message_queue(key_t key);
int get_message_queue(key_t key);
int remove_message_queue(int msqid);
int send_message(int msqid, const void *msgp, size_t msgsz);
int receive_message(int msqid, void *msgp, size_t msgsz, long msgtyp);
#endif
