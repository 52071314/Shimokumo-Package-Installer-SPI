/**
 * config.c - Configuration management for SPI
 */

#include "spi.h"

int config_init_default(void)
{
    FILE *fp;

    /* Create default sources.list */
    fp = fopen(SPI_SOURCES_FILE, "w");
    if (!fp) {
        log_msg(LOG_ERROR, "无法创建默认源列表: %s (%s)", SPI_SOURCES_FILE, strerror(errno));
        return -1;
    }
    fprintf(fp, "# SPI 软件源列表\n");
    fprintf(fp, "# 格式: deb <URL> <发行版> <组件>\n");
    fprintf(fp, "# 以 # 开头的行为注释，以 ! 开头的行将被禁用\n");
    fprintf(fp, "#\n");
    fprintf(fp, "# Ubuntu 官方源\n");
    fprintf(fp, "deb http://archive.ubuntu.com/ubuntu jammy main restricted universe multiverse\n");
    fprintf(fp, "deb http://archive.ubuntu.com/ubuntu jammy-updates main restricted universe multiverse\n");
    fprintf(fp, "deb http://archive.ubuntu.com/ubuntu jammy-security main restricted universe multiverse\n");
    fprintf(fp, "#\n");
    fprintf(fp, "# Debian 官方源\n");
    fprintf(fp, "# deb http://deb.debian.org/debian bookworm main contrib non-free non-free-firmware\n");
    fprintf(fp, "# deb http://deb.debian.org/debian bookworm-updates main contrib non-free non-free-firmware\n");
    fprintf(fp, "# deb http://security.debian.org/debian-security bookworm-security main contrib non-free non-free-firmware\n");
    fprintf(fp, "#\n");
    fprintf(fp, "# 清华大学镜像源\n");
    fprintf(fp, "# deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu jammy main restricted universe multiverse\n");
    fprintf(fp, "# deb https://mirrors.tuna.tsinghua.edu.cn/debian bookworm main contrib non-free\n");
    fprintf(fp, "#\n");
    fprintf(fp, "# 阿里云镜像源\n");
    fprintf(fp, "# deb https://mirrors.aliyun.com/ubuntu jammy main restricted universe multiverse\n");
    fprintf(fp, "# deb https://mirrors.aliyun.com/debian bookworm main contrib non-free\n");
    fprintf(fp, "\n");
    fclose(fp);

    /* Create default spi.conf */
    fp = fopen(SPI_CONF_FILE, "w");
    if (!fp) {
        log_msg(LOG_ERROR, "无法创建配置文件: %s (%s)", SPI_CONF_FILE, strerror(errno));
        return -1;
    }
    fprintf(fp, "# SPI 主配置文件\n");
    fprintf(fp, "\n");
    fprintf(fp, "[general]\n");
    fprintf(fp, "# 架构设置\n");
    fprintf(fp, "Architecture=amd64\n");
    fprintf(fp, "\n");
    fprintf(fp, "# 并行下载数\n");
    fprintf(fp, "ParallelDownloads=4\n");
    fprintf(fp, "\n");
    fprintf(fp, "# 是否在安装后自动清理缓存\n");
    fprintf(fp, "CleanAfterInstall=no\n");
    fprintf(fp, "\n");
    fprintf(fp, "[network]\n");
    fprintf(fp, "# 下载超时时间（秒）\n");
    fprintf(fp, "Timeout=30\n");
    fprintf(fp, "\n");
    fprintf(fp, "# 重试次数\n");
    fprintf(fp, "Retries=3\n");
    fprintf(fp, "\n");
    fprintf(fp, "[paths]\n");
    fprintf(fp, "# 缓存目录\n");
    fprintf(fp, "CacheDir=" SPI_CACHE_DIR "\n");
    fprintf(fp, "\n");
    fprintf(fp, "# 数据库目录\n");
    fprintf(fp, "StateDir=" SPI_STATE_DIR "\n");
    fprintf(fp, "\n");
    fclose(fp);

    print_ok("已创建默认配置文件");
    printf("  源列表: %s\n", SPI_SOURCES_FILE);
    printf("  主配置: %s\n", SPI_CONF_FILE);

    return 0;
}

int config_load(void)
{
    /* Initialize default paths */
    snprintf(g_ctx.config_dir, sizeof(g_ctx.config_dir), "%s", SPI_CONF_DIR);
    snprintf(g_ctx.cache_dir, sizeof(g_ctx.cache_dir), "%s", SPI_CACHE_DIR);
    snprintf(g_ctx.sources_file, sizeof(g_ctx.sources_file), "%s", SPI_SOURCES_FILE);
    snprintf(g_ctx.state_db, sizeof(g_ctx.state_db), "%s", SPI_STATE_DB);

    g_ctx.source_count = 0;
    g_ctx.package_count = 0;
    g_ctx.verbose = false;
    g_ctx.no_color = false;
    g_ctx.assume_yes = false;

    return 0;
}

int ensure_dirs(void)
{
    int ret = 0;

    if (!is_dir(SPI_CONF_DIR)) {
        if (mkdir_p(SPI_CONF_DIR, 0755) != 0) ret = -1;
    }
    if (!is_dir(SPI_CACHE_DIR)) {
        if (mkdir_p(SPI_CACHE_DIR, 0755) != 0) ret = -1;
    }
    if (!is_dir(SPI_CACHE_PKG)) {
        if (mkdir_p(SPI_CACHE_PKG, 0755) != 0) ret = -1;
    }
    if (!is_dir(SPI_CACHE_LIST)) {
        if (mkdir_p(SPI_CACHE_LIST, 0755) != 0) ret = -1;
    }
    if (!is_dir(SPI_STATE_DIR)) {
        if (mkdir_p(SPI_STATE_DIR, 0755) != 0) ret = -1;
    }

    return ret;
}
