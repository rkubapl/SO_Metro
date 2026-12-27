#ifndef COMMON_H
#define COMMON_H

#define BUFFER_SIZE 512

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} LogLevel;

void init_logger(const char* name);
void save_log(LogLevel level, const char *format, ...);
#endif