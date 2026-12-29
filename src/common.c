#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>
#include <errno.h>
#include <limits.h>

#include "common.h"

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

void save_log(LogLevel level, const char *format, ...) {
    char message[BUFFER_SIZE];

    va_list args;
    va_start(args, format);

    int len = vsnprintf(message, sizeof(message), format, args);

    va_end(args);

    if (len < 0 || (size_t)len >= sizeof(message)) {
        fprintf(stderr, "Log message formatting error\n");
        return;
    }

    int fd = open("logs.txt", O_CREAT | O_WRONLY | O_APPEND, 0600);

    if (fd == -1) {
        perror("open (logs.txt)");
        exit(EXIT_FAILURE);
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[100];

    if (t == NULL) {
        perror("localtime");
        close(fd);
        return;
    }

    strftime(timestamp, sizeof(timestamp), "%d-%m-%Y %H:%M:%S", t);

    char buf[BUFFER_SIZE];

    int n = snprintf(buf, sizeof(buf),
                     "[%s] [%-5s] [%-20s] [PID:%-10d]: %s\n",
                     timestamp, level_names[level],
                     program_name, getpid(), message);

    if (n < 0 || (size_t)n >= sizeof(buf)) {
        fprintf(stderr, "Log message formatting error\n");
        close(fd);
        return;
    }

    ssize_t written = write(fd, buf, (size_t)n);

    if (written == -1) {
        perror("write (logs.txt)");
        exit(EXIT_FAILURE);
    }

    if (written != n) {
        fprintf(stderr, "Incomplete log write\n");
    }

    if (close(fd) == -1) {
        perror("close (logs.txt)");
        exit(EXIT_FAILURE);
    }
}

int random_range(int min, int max) {
    return min + rand() % (max - min + 1);
}

int parse_int(const char *str, int *result) {
    if (str == NULL || result == NULL)
        return -1;

    char *endptr;
    long value = strtol(str, &endptr, 10);

    if (errno == ERANGE || value < INT_MIN || value > INT_MAX || endptr == str || *endptr != '\0')
        return -1;

    *result = (int)value;
    return 0;
}