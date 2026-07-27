/**
 * log.c - Logging subsystem for SPI
 */

#include "spi.h"
#include <time.h>

static FILE *g_log_fp = NULL;
static LogLevel g_log_level = LOG_INFO;

void log_init(void)
{
    if (g_log_fp) return;

    g_log_fp = fopen(SPI_LOG_FILE, "a");
    if (!g_log_fp) {
        /* Cannot open log file, use stderr as fallback */
        g_log_fp = stderr;
    }
}

void log_set_level(LogLevel level)
{
    g_log_level = level;
}

void log_msg(LogLevel level, const char *fmt, ...)
{
    if (level < g_log_level) return;

    const char *level_str[] = {
        "DEBUG", "INFO ", "WARN ", "ERROR", "FATAL"
    };

    char timestamp[64];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);

    va_list args;
    va_start(args, fmt);

    fprintf(g_log_fp, "[%s] [%s] ", timestamp, level_str[level]);
    vfprintf(g_log_fp, fmt, args);
    fprintf(g_log_fp, "\n");
    fflush(g_log_fp);

    /* Also print FATAL/ERROR to stderr */
    if (level >= LOG_ERROR && g_log_fp != stderr) {
        va_start(args, fmt);
        fprintf(stderr, "[%s] [%s] ", timestamp, level_str[level]);
        vfprintf(stderr, fmt, args);
        fprintf(stderr, "\n");
        va_end(args);
    }

    va_end(args);
}

void log_close(void)
{
    if (g_log_fp && g_log_fp != stderr) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}
