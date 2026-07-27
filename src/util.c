/**
 * util.c - Utility functions for SPI
 */

#include "spi.h"
#include <time.h>

/* Global context */
SpiContext g_ctx;

void print_usage(void)
{
    printf(COLOR_BOLD "SPI - Shimokumo Package Installer v" SPI_VERSION COLOR_RESET "\n\n");
    printf("用法: spi <命令> [选项] [参数]\n\n");
    printf("命令:\n");
    printf("  init                          初始化配置目录和默认源\n");
    printf("  update                        更新软件源索引\n");
    printf("  install <软件包> [...]         安装软件包\n");
    printf("  remove <软件包> [...]         卸载软件包\n");
    printf("  search <关键词>               搜索软件包\n");
    printf("  list                          列出已安装的软件包\n");
    printf("  show <软件包>                 显示软件包详细信息\n");
    printf("  sources                       管理软件源\n");
    printf("    sources list                列出所有软件源\n");
    printf("    sources add <URL> <发行版> <组件> [deb|deb-src]\n");
    printf("    sources remove <序号>        删除指定软件源\n");
    printf("    sources enable <序号>        启用指定软件源\n");
    printf("    sources disable <序号>       禁用指定软件源\n");
    printf("  clean                         清理缓存\n");
    printf("\n选项:\n");
    printf("  -y, --yes                     自动确认所有提示\n");
    printf("  -v, --verbose                 显示详细输出\n");
    printf("  --no-color                    禁用彩色输出\n");
    printf("  -h, --help                    显示帮助信息\n");
    printf("  -V, --version                 显示版本信息\n");
    printf("\n配置文件:\n");
    printf("  " SPI_SOURCES_FILE "    软件源列表\n");
    printf("  " SPI_CONF_FILE "       主配置文件\n");
    printf("  " SPI_STATE_DB "    已安装软件包数据库\n");
    printf("\n示例:\n");
    printf("  spi init\n");
    printf("  spi sources add http://archive.ubuntu.com/ubuntu jammy main\n");
    printf("  spi update\n");
    printf("  spi search vim\n");
    printf("  spi install vim\n");
    printf("  spi sources list\n");
    printf("\n");
}

void print_version(void)
{
    printf("spi " SPI_VERSION "\n");
    printf("Architecture: %s\n", SPI_ARCH);
    printf("SPI - Shimokumo Package Installer\n");
    printf("Copyright (c) 2026 Shimokumo Project\n");
    printf("Licensed under MIT License\n");
}

int mkdir_p(const char *path, mode_t mode)
{
    char tmp[MAX_PATH_LEN];
    char *p = NULL;
    size_t len;

    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    if (len > 0 && tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }

    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) {
                log_msg(LOG_ERROR, "创建目录失败: %s (%s)", tmp, strerror(errno));
                return -1;
            }
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) {
        log_msg(LOG_ERROR, "创建目录失败: %s (%s)", tmp, strerror(errno));
        return -1;
    }

    return 0;
}

int file_exists(const char *path)
{
    return access(path, F_OK) == 0;
}

int is_dir(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode);
}

int copy_file(const char *src, const char *dst)
{
    FILE *f_src = fopen(src, "rb");
    if (!f_src) {
        log_msg(LOG_ERROR, "无法打开源文件: %s (%s)", src, strerror(errno));
        return -1;
    }

    FILE *f_dst = fopen(dst, "wb");
    if (!f_dst) {
        fclose(f_src);
        log_msg(LOG_ERROR, "无法创建目标文件: %s (%s)", dst, strerror(errno));
        return -1;
    }

    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f_src)) > 0) {
        if (fwrite(buf, 1, n, f_dst) != n) {
            fclose(f_src);
            fclose(f_dst);
            log_msg(LOG_ERROR, "写入文件失败: %s", dst);
            return -1;
        }
    }

    fclose(f_src);
    fclose(f_dst);
    return 0;
}

int file_get_size(const char *path, long *size)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    *size = st.st_size;
    return 0;
}

char *trim_whitespace(char *str)
{
    if (!str) return NULL;

    /* Trim leading whitespace */
    char *start = str;
    while (*start && isspace((unsigned char)*start)) start++;

    if (*start == '\0') {
        *str = '\0';
        return str;
    }

    /* Trim trailing whitespace */
    char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }

    /* Move trimmed string to beginning */
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    return str;
}

char *get_timestamp(void)
{
    static char buf[64];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);
    return buf;
}

int acquire_lock(void)
{
    if (file_exists(SPI_LOCK_FILE)) {
        pid_t pid = 0;
        FILE *fp = fopen(SPI_LOCK_FILE, "r");
        if (fp) {
            fscanf(fp, "%d", &pid);
            fclose(fp);
        }
        if (pid > 0 && kill(pid, 0) == 0) {
            print_err("另一个spi进程正在运行，请等待其完成");
            fprintf(stderr, "  (PID: %d, 锁文件: %s)\n", pid, SPI_LOCK_FILE);
            return -1;
        }
        /* Stale lock file, remove it */
        log_msg(LOG_WARN, "发现过期锁文件，自动清理 (PID: %d)", pid);
        unlink(SPI_LOCK_FILE);
    }

    FILE *fp = fopen(SPI_LOCK_FILE, "w");
    if (!fp) {
        print_err("无法创建锁文件");
        return -1;
    }
    fprintf(fp, "%d", getpid());
    fclose(fp);
    return 0;
}

void release_lock(void)
{
    unlink(SPI_LOCK_FILE);
}

/* ========== Color Output ========== */

void print_color(const char *color, const char *fmt, ...)
{
    if (g_ctx.no_color || strcmp(color, COLOR_RESET) == 0) {
        va_list args;
        va_start(args, fmt);
        vprintf(fmt, args);
        va_end(args);
        return;
    }

    va_list args;
    va_start(args, fmt);
    printf("%s", color);
    vprintf(fmt, args);
    printf("%s", COLOR_RESET);
    va_end(args);
}

void print_ok(const char *msg)
{
    print_color(COLOR_GREEN, "✓ %s", msg);
}

void print_err(const char *msg)
{
    print_color(COLOR_RED, "✗ %s", msg);
}

void print_warn(const char *msg)
{
    print_color(COLOR_YELLOW, "⚠ %s", msg);
}

void print_info(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    if (g_ctx.no_color) {
        printf("ℹ ");
        vprintf(fmt, args);
    } else {
        printf("%sℹ " COLOR_RESET, COLOR_CYAN);
        vprintf(fmt, args);
    }
    va_end(args);
}

void print_step(int step, int total, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    printf(COLOR_BOLD "[%d/%d] " COLOR_RESET, step, total);
    vprintf(fmt, args);
    printf("\n");
    va_end(args);
}

void print_progress_bar(int current, int total, const char *label)
{
    if (g_ctx.no_color) {
        printf("  %s: %d/%d\n", label, current, total);
        return;
    }

    int bar_width = 40;
    float progress = (total > 0) ? (float)current / (float)total : 0;

    printf("\r  ");
    printf(COLOR_BOLD "%s" COLOR_RESET " [", label);
    int pos = (int)(bar_width * progress);
    for (int i = 0; i < bar_width; i++) {
        if (i < pos) printf("█");
        else if (i == pos) printf("▓");
        else printf("░");
    }
    printf("] %3d%%", (int)(progress * 100));
    fflush(stdout);

    if (current >= total) {
        printf("\n");
    }
}
