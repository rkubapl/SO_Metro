#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <errno.h>
#include <limits.h>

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

int receive_message_nowait(int msqid, void *msgp, size_t msgsz, long msgtyp) {
    if (msgrcv(msqid, msgp, msgsz, msgtyp, IPC_NOWAIT) == -1) {
        if (errno == ENOMSG)
            return 0;

        perror("msgrcv (IPC_NOWAIT)");
        return -1;
    }

    return 1;
}

int get_queue_length(int msqid) {
    struct msqid_ds info;

    if (msgctl(msqid, IPC_STAT, &info) == -1) {
        perror("msgctl (IPC_STAT)");
        return -1;
    }

    return (int)info.msg_qnum;
}

int create_semaphore_set(key_t key, int count) {
    int id = semget(key, count, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);
    if (id == -1) {
        perror("semget");
        return -1;
    }
    return id;
}

int get_semaphore_set(key_t key) {
    int sem_id = semget(key, 0, 0);

    if (sem_id == -1) {
        perror("semget (get)");
        return -1;
    }

    return sem_id;
}

int set_semaphore_value(int sem_id, int index, int value) {
    union semun arg = { .val = value };
    if (semctl(sem_id, index, SETVAL, arg) == -1) {
        perror("semctl (SETVAL)");
        return -1;
    }
    return 0;
}

static int apply_sem_op(int sem_id, int index, short change) {
    if (index < 0 || index > USHRT_MAX) {
        errno = EINVAL;
        perror("semop (index)");
        return -1;
    }

    struct sembuf op = {
        .sem_num = (unsigned short)index,
        .sem_op = change,
        .sem_flg = 0
    };

    if (semop(sem_id, &op, 1) == -1) {
        perror("semop");
        return -1;
    }

    return 0;
}

int semaphore_wait_zero(int sem_id, int index) {
    return apply_sem_op(sem_id, index, 0);
}

int semaphore_increment(int sem_id, int index) {
    return apply_sem_op(sem_id, index, 1);
}

int semaphore_decrement(int sem_id, int index) {
    return apply_sem_op(sem_id, index, -1);
}

int remove_semaphore_set(int sem_id) {
    if (semctl(sem_id, 0, IPC_RMID) == -1) {
        perror("semctl (IPC_RMID)");
        return -1;
    }
    return 0;
}