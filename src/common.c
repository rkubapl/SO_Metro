#include "common.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <time.h>

static const char *level_names[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR"
};

static const char *program_name = "unknown";

void init_logger(const char *name) {
    program_name = name;
}

void save_log(LogLevel level, const char *message) {
    int fd = open("logs.txt", O_CREAT | O_WRONLY | O_APPEND, 0600);

    if (fd == -1) {
        perror("open (logs.txt)");
        exit(1);
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[100];

    strftime(timestamp, sizeof(timestamp), "%d-%m-%Y %H:%M:%S", t);

    char buf[BUFFER_SIZE];
    int n = snprintf(buf,  sizeof(buf), "[%s] [%-5s] [%-20s] [PID:%-10d]: %s\n", timestamp, level_names[level], program_name, getpid(), message);
    
    if (n < 0 || (size_t)n >= sizeof(buf)) {
        fprintf(stderr, "Log message formatting error\n");
        close(fd);
        return;
    }

    if (write(fd, buf, n) == -1) {
        perror("write (logs.txt)");
        exit(1);
    }

    if (close(fd) == -1) {
        perror("close (logs.txt)");
        exit(1);
    }
}