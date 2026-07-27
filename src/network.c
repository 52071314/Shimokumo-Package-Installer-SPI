/**
 * network.c - Network download operations for SPI
 * 
 * Uses wget or curl as download backend. Falls back gracefully.
 */

#include "spi.h"

/**
 * Detect which download tool is available
 * Returns: "wget" or "curl" or NULL
 */
static const char *detect_download_tool(void)
{
    static char tool[16] = {0};

    if (tool[0] != '\0') return tool;

    /* Try wget first */
    if (system("which wget > /dev/null 2>&1") == 0) {
        snprintf(tool, sizeof(tool), "wget");
        return tool;
    }

    /* Try curl */
    if (system("which curl > /dev/null 2>&1") == 0) {
        snprintf(tool, sizeof(tool), "curl");
        return tool;
    }

    return NULL;
}

/**
 * Check if a URL is reachable
 */
int net_check_url(const char *url)
{
    const char *tool = detect_download_tool();
    if (!tool) {
        log_msg(LOG_ERROR, "未找到下载工具 (需要 wget 或 curl)");
        return -1;
    }

    char cmd[MAX_LINE_LEN];
    int ret;

    if (strcmp(tool, "wget") == 0) {
        snprintf(cmd, sizeof(cmd),
                 "wget -q --spider --timeout=10 '%s' 2>/dev/null", url);
    } else {
        snprintf(cmd, sizeof(cmd),
                 "curl -s -o /dev/null --connect-timeout 10 --max-time 15 -I '%s' 2>/dev/null", url);
    }

    ret = system(cmd);
    log_msg(LOG_DEBUG, "检查URL: %s -> %s", url, ret == 0 ? "成功" : "失败");

    return (ret == 0) ? 0 : -1;
}

/**
 * Download a file from URL to local path
 * show_progress: whether to show download progress
 */
int net_download(const char *url, const char *output_path, bool show_progress)
{
    const char *tool = detect_download_tool();
    if (!tool) {
        print_err("未找到下载工具");
        printf("  请安装 wget 或 curl: apt install wget curl\n");
        return -1;
    }

    char cmd[MAX_LINE_LEN * 2];
    int ret;

    if (strcmp(tool, "wget") == 0) {
        if (show_progress && !g_ctx.no_color) {
            snprintf(cmd, sizeof(cmd),
                     "wget -q --show-progress --timeout=30 --tries=3 "
                     "-O '%s' '%s' 2>&1", output_path, url);
        } else {
            snprintf(cmd, sizeof(cmd),
                     "wget -q --timeout=30 --tries=3 -O '%s' '%s' 2>&1",
                     output_path, url);
        }
    } else {
        if (show_progress && !g_ctx.no_color) {
            snprintf(cmd, sizeof(cmd),
                     "curl -L --progress-bar --connect-timeout 30 --max-time 120 "
                     "-o '%s' '%s' 2>&1", output_path, url);
        } else {
            snprintf(cmd, sizeof(cmd),
                     "curl -L -s --connect-timeout 30 --max-time 120 "
                     "-o '%s' '%s' 2>&1", output_path, url);
        }
    }

    log_msg(LOG_INFO, "下载: %s -> %s", url, output_path);

    if (show_progress) {
        ret = system(cmd);
    } else {
        /* Capture output for error reporting */
        FILE *fp = popen(cmd, "r");
        if (!fp) {
            log_msg(LOG_ERROR, "无法执行下载命令");
            return -1;
        }

        char buf[512];
        if (fgets(buf, sizeof(buf), fp) && g_ctx.verbose) {
            printf("    %s", buf);
        }

        ret = pclose(fp);
    }

    if (ret != 0) {
        log_msg(LOG_ERROR, "下载失败: %s (返回码: %d)", url, ret);
        return -1;
    }

    /* Verify file was downloaded */
    if (!file_exists(output_path)) {
        log_msg(LOG_ERROR, "下载文件不存在: %s", output_path);
        return -1;
    }

    long fsize = 0;
    file_get_size(output_path, &fsize);
    if (fsize == 0) {
        log_msg(LOG_WARN, "下载文件为空: %s", output_path);
        return -1;
    }

    log_msg(LOG_DEBUG, "下载完成: %s (%ld bytes)", output_path, fsize);
    return 0;
}

/**
 * Download URL content into memory buffer
 */
int net_download_to_mem(const char *url, char *buf, size_t buf_size)
{
    const char *tool = detect_download_tool();
    if (!tool) {
        log_msg(LOG_ERROR, "未找到下载工具");
        return -1;
    }

    char tmpfile[MAX_PATH_LEN];
    snprintf(tmpfile, sizeof(tmpfile), "/tmp/spi_download_%d", getpid());

    if (net_download(url, tmpfile, false) != 0) {
        return -1;
    }

    FILE *fp = fopen(tmpfile, "r");
    if (!fp) {
        unlink(tmpfile);
        return -1;
    }

    size_t nread = fread(buf, 1, buf_size - 1, fp);
    buf[nread] = '\0';
    fclose(fp);
    unlink(tmpfile);

    return (int)nread;
}
