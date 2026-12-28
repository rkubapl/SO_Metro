#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#include "ipc.h"
#include "common.h"

int create_message_queue(key_t key) {
    int msqid = msgget(key, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);

    if (msqid == -1) {
        perror("msgget");
        return -1;
    }
    
    return msqid;
}


int get_message_queue(key_t key) {
    int msqid = msgget(key, 0);

    if (msqid == -1) {
        perror("msgget");
        return -1;
    }

    return msqid;
}

int remove_message_queue(int msqid) {
    if (msgctl(msqid, IPC_RMID, NULL) == -1) {
        perror("msgctl (IPC_RMID)");
        return -1;
    }

    return 0;
}

int send_message(int msqid, const void *msgp, size_t msgsz) {
    if (msgsnd(msqid, msgp, msgsz, 0) == -1) {
        perror("msgsnd");
        return -1;
    }

    return 0;
}

int receive_message(int msqid, void *msgp, size_t msgsz, long msgtyp) {
    if (msgrcv(msqid, msgp, msgsz, msgtyp, 0) == -1) {
        perror("msgrcv");
        return -1;
    }

    return 0;
}