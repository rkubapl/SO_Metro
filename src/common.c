#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <stdarg.h>
#include <errno.h>
#include <limits.h>

#include "common.h"

#include <signal.h>

static const char *level_names[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR"
};

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_WHITE   "\033[37m"

static const char *level_colors[] = {
    [LOG_DEBUG] = COLOR_CYAN,
    [LOG_INFO]  = COLOR_GREEN,
    [LOG_WARN]  = COLOR_YELLOW,
    [LOG_ERROR] = COLOR_RED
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

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[100];

    if (t == NULL) {
        perror("localtime");
        return;
    }

    if (strftime(timestamp, sizeof(timestamp), "%d-%m-%Y %H:%M:%S", t) == 0) {
        fprintf(stderr, "Timestamp formatting error\n");
        return;
    }

    char buf[BUFFER_SIZE + 128];

    int n = snprintf(buf, sizeof(buf),
                     "[%s] [%s%-5s%s] [%-10s] [PID:%-10d]: %s\n",
                     timestamp, level_colors[level], level_names[level], COLOR_RESET,
                     program_name, getpid(), message);

    if (n < 0 || (size_t)n >= sizeof(buf)) {
        fprintf(stderr, "Log message formatting error\n");
        return;
    }

    printf("%s", buf);

    int fd = open("logs.txt", O_CREAT | O_WRONLY | O_APPEND, 0600);

    if (fd == -1) {
        perror("open (logs.txt)");
        return;
    }

    ssize_t written = write(fd, buf, (size_t)n);

    if (written == -1) {
        perror("write (logs.txt)");
    } else if (written != n) {
        fprintf(stderr, "Incomplete log write\n");
    }

    if (close(fd) == -1) {
        perror("close (logs.txt)");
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

int terminate_process(pid_t pid) {
    if (pid <= 0) return 0;

    if (kill(pid, SIGTERM) == -1) {
        if (errno == ESRCH) // Proces nie istnieje
            return 0;

        perror("kill");
        save_log(LOG_ERROR, "Blad zakonczenia procesu PID=%d", pid);
        return -1;
    }

    return 0;
}

pid_t start_process(const char *path) {
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        save_log(LOG_ERROR, "Blad tworzenia procesu %s", path);
        return -1;
    }

    if (pid == 0) {
        execl(path, path, (char *)NULL);
        perror(path);
        _exit(EXIT_FAILURE);
    }

    return pid;
}

