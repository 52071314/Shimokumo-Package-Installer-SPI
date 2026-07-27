/**
 * spi.h - SPI Shimokumo Package Installer
 * 
 * A lightweight Linux package manager with custom sources.list support,
 * network download, software update and package installation capabilities.
 * 
 * Copyright (c) 2026 Shimokumo Project
 * Licensed under MIT License
 */

#ifndef SPI_H
#define SPI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <stdarg.h>
#include <limits.h>
#include <libgen.h>
#include <ctype.h>
#include <strings.h>
#include <signal.h>

/* ========== Version & Constants ========== */
#define SPI_VERSION      "1.0.0"
#define SPI_NAME         "spi"

#ifndef SPI_ARCH
#  if defined(__aarch64__) || defined(_M_ARM64)
#    define SPI_ARCH "aarch64"
#  elif defined(__x86_64__) || defined(_M_X64)
#    define SPI_ARCH "amd64"
#  elif defined(__arm__)
#    define SPI_ARCH "arm"
#  else
#    define SPI_ARCH "unknown"
#  endif
#endif

#ifndef SPI_CONF_DIR
#define SPI_CONF_DIR     "/etc/spi"
#endif
#ifndef SPI_CONF_FILE
#define SPI_CONF_FILE    "/etc/spi/spi.conf"
#endif
#ifndef SPI_SOURCES_FILE
#define SPI_SOURCES_FILE "/etc/spi/sources.list"
#endif
#ifndef SPI_CACHE_DIR
#define SPI_CACHE_DIR    "/var/cache/spi"
#endif
#ifndef SPI_CACHE_PKG
#define SPI_CACHE_PKG    "/var/cache/spi/packages"
#endif
#ifndef SPI_CACHE_LIST
#define SPI_CACHE_LIST   "/var/cache/spi/lists"
#endif
#ifndef SPI_STATE_DIR
#define SPI_STATE_DIR    "/var/lib/spi"
#endif
#ifndef SPI_STATE_DB
#define SPI_STATE_DB     "/var/lib/spi/installed.db"
#endif
#ifndef SPI_LOCK_FILE
#define SPI_LOCK_FILE    "/var/run/spi.lock"
#endif
#ifndef SPI_LOG_FILE
#define SPI_LOG_FILE     "/var/log/spi.log"
#endif

#define MAX_LINE_LEN      4096
#define MAX_SOURCES       128
#define MAX_PKG_NAME      256
#define MAX_URL_LEN       2048
#define MAX_PATH_LEN      PATH_MAX
#define MAX_LIST_LEN      65536

/* ========== Color Output ========== */
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

/* ========== Data Structures ========== */

/* Source entry in sources.list */
typedef struct {
    bool enabled;
    char url[MAX_URL_LEN];
    char dist[MAX_PKG_NAME];     /* distribution name, e.g. "stable", "main" */
    char components[MAX_PKG_NAME]; /* components, e.g. "main contrib" */
    char type[MAX_PKG_NAME];     /* "deb" or "deb-src" */
} SourceEntry;

/* Package information */
typedef struct {
    char name[MAX_PKG_NAME];
    char version[MAX_PKG_NAME];
    char description[MAX_LINE_LEN];
    char section[MAX_PKG_NAME];
    char maintainer[MAX_PKG_NAME];
    char arch[MAX_PKG_NAME];
    char filename[MAX_PATH_LEN];  /* relative path in repo */
    char size[MAX_PKG_NAME];       /* package size string */
    char depends[MAX_LINE_LEN];    /* dependency list */
    char source_url[MAX_URL_LEN];  /* full URL for download */
    char install_date[MAX_PKG_NAME]; /* installation timestamp */
    char status[MAX_PKG_NAME];      /* install status string */
    bool installed;
} PackageInfo;

/* Database entry for installed packages */
typedef struct {
    char name[MAX_PKG_NAME];
    char version[MAX_PKG_NAME];
    char install_date[MAX_PKG_NAME];
    char status[MAX_PKG_NAME];     /* "install ok installed" */
} InstalledPkg;

/* ========== Global State ========== */
typedef struct {
    SourceEntry sources[MAX_SOURCES];
    int source_count;
    PackageInfo *packages[MAX_LIST_LEN];
    int package_count;
    char config_dir[MAX_PATH_LEN];
    char cache_dir[MAX_PATH_LEN];
    char sources_file[MAX_PATH_LEN];
    char state_db[MAX_PATH_LEN];
    bool verbose;
    bool no_color;
    bool assume_yes;
} SpiContext;

extern SpiContext g_ctx;

/* ========== Logging ========== */
typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_FATAL
} LogLevel;

void log_init(void);
void log_set_level(LogLevel level);
void log_msg(LogLevel level, const char *fmt, ...);
void log_close(void);

/* ========== Utility Functions ========== */
void print_usage(void);
void print_version(void);
int mkdir_p(const char *path, mode_t mode);
int file_exists(const char *path);
int is_dir(const char *path);
int copy_file(const char *src, const char *dst);
int file_get_size(const char *path, long *size);
char *trim_whitespace(char *str);
char *get_timestamp(void);
int acquire_lock(void);
void release_lock(void);

/* ========== Output Helpers ========== */
void print_color(const char *color, const char *fmt, ...);
void print_ok(const char *msg);
void print_err(const char *msg);
void print_warn(const char *msg);
void print_info(const char *fmt, ...);
void print_step(int step, int total, const char *fmt, ...);
void print_progress_bar(int current, int total, const char *label);

/* ========== Sources Management ========== */
int sources_load(void);
int sources_save(void);
int sources_add(const char *url, const char *dist, const char *components, const char *type);
int sources_remove(int index);
int sources_list(void);
int sources_enable(int index, bool enable);

/* ========== Package Database ========== */
int pkgdb_load(void);
int pkgdb_save(void);
int pkgdb_add(const PackageInfo *pkg);
int pkgdb_remove(const char *name);
InstalledPkg *pkgdb_find(const char *name);
int pkgdb_list_installed(void);

/* ========== Network Operations ========== */
int net_download(const char *url, const char *output_path, bool show_progress);
int net_download_to_mem(const char *url, char *buf, size_t buf_size);
int net_check_url(const char *url);

/* ========== Package Operations ========== */
int cmd_update(int argc, char **argv);
int cmd_install(int argc, char **argv);
int cmd_remove(int argc, char **argv);
int cmd_search(int argc, char **argv);
int cmd_list(int argc, char **argv);
int cmd_show(int argc, char **argv);
int cmd_sources(int argc, char **argv);
int cmd_clean(int argc, char **argv);
int cmd_init(int argc, char **argv);

/* ========== Config Management ========== */
int config_load(void);
int config_init_default(void);

/* ========== Main Entry ========== */
int parse_args(int argc, char **argv);
int ensure_dirs(void);

#endif /* SPI_H */
