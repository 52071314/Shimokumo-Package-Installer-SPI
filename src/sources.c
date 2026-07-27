/**
 * sources.c - Software sources management for SPI
 */

#include "spi.h"

int sources_load(void)
{
    FILE *fp = fopen(g_ctx.sources_file, "r");
    if (!fp) {
        log_msg(LOG_WARN, "源列表文件不存在: %s", g_ctx.sources_file);
        return -1;
    }

    char line[MAX_LINE_LEN];
    int line_num = 0;
    g_ctx.source_count = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        char *trimmed = trim_whitespace(line);

        /* Skip empty lines */
        if (*trimmed == '\0') continue;

        /* Skip comments */
        if (*trimmed == '#') continue;

        SourceEntry *src = &g_ctx.sources[g_ctx.source_count];

        /* Check if disabled (starts with '!') */
        if (*trimmed == '!') {
            src->enabled = false;
            trimmed++;
        } else {
            src->enabled = true;
        }

        /* Parse: deb <url> <dist> <components...> */
        char *saveptr = NULL;
        char *token = strtok_r(trimmed, " \t", &saveptr);
        if (!token) continue;

        /* Type: deb or deb-src */
        if (strcmp(token, "deb") == 0) {
            snprintf(src->type, sizeof(src->type), "deb");
        } else if (strcmp(token, "deb-src") == 0) {
            snprintf(src->type, sizeof(src->type), "deb-src");
        } else {
            log_msg(LOG_WARN, "忽略无效源类型 (行 %d): %s", line_num, token);
            continue;
        }

        /* URL */
        token = strtok_r(NULL, " \t", &saveptr);
        if (!token) {
            log_msg(LOG_WARN, "缺少URL (行 %d)", line_num);
            continue;
        }
        snprintf(src->url, sizeof(src->url), "%s", token);

        /* Distribution */
        token = strtok_r(NULL, " \t", &saveptr);
        if (!token) {
            log_msg(LOG_WARN, "缺少发行版名 (行 %d)", line_num);
            continue;
        }
        snprintf(src->dist, sizeof(src->dist), "%s", token);

        /* Components (rest of line) */
        char *comp = NULL;
        while ((token = strtok_r(NULL, " \t", &saveptr)) != NULL) {
            if (!comp) {
                snprintf(src->components, sizeof(src->components), "%s", token);
                comp = src->components + strlen(src->components);
            } else {
                snprintf(comp, sizeof(src->components) - (comp - src->components), " %s", token);
                comp += strlen(comp);
            }
        }

        if (g_ctx.source_count < MAX_SOURCES - 1) {
            g_ctx.source_count++;
        } else {
            log_msg(LOG_WARN, "源数量已达上限 (%d)，忽略剩余源", MAX_SOURCES);
            break;
        }
    }

    fclose(fp);
    log_msg(LOG_INFO, "已加载 %d 个软件源", g_ctx.source_count);
    return 0;
}

int sources_save(void)
{
    FILE *fp = fopen(g_ctx.sources_file, "w");
    if (!fp) {
        log_msg(LOG_ERROR, "无法写入源列表: %s (%s)", g_ctx.sources_file, strerror(errno));
        return -1;
    }

    fprintf(fp, "# SPI 软件源列表\n");
    fprintf(fp, "# 格式: deb <URL> <发行版> <组件>\n");
    fprintf(fp, "# 以 # 开头的行为注释，以 ! 开头的行将被禁用\n");
    fprintf(fp, "\n");

    for (int i = 0; i < g_ctx.source_count; i++) {
        SourceEntry *src = &g_ctx.sources[i];
        if (!src->enabled) {
            fprintf(fp, "! %s %s %s %s\n", src->type, src->url, src->dist, src->components);
        } else {
            fprintf(fp, "%s %s %s %s\n", src->type, src->url, src->dist, src->components);
        }
    }

    fclose(fp);
    log_msg(LOG_INFO, "已保存 %d 个软件源", g_ctx.source_count);
    return 0;
}

int sources_add(const char *url, const char *dist, const char *components, const char *type)
{
    if (g_ctx.source_count >= MAX_SOURCES) {
        print_err("软件源数量已达上限");
        return -1;
    }

    SourceEntry *src = &g_ctx.sources[g_ctx.source_count];
    src->enabled = true;
    snprintf(src->url, sizeof(src->url), "%s", url);
    snprintf(src->dist, sizeof(src->dist), "%s", dist);
    snprintf(src->components, sizeof(src->components), "%s", components);
    snprintf(src->type, sizeof(src->type), "%s",
             (type && strcmp(type, "deb-src") == 0) ? "deb-src" : "deb");

    g_ctx.source_count++;
    print_ok("已添加软件源");
    printf("  %s %s %s %s\n", src->type, src->url, src->dist, src->components);

    return sources_save();
}

int sources_remove(int index)
{
    if (index < 1 || index > g_ctx.source_count) {
        print_err("无效的源序号");
        printf("  有效范围: 1-%d\n", g_ctx.source_count);
        return -1;
    }

    index--; /* Convert to 0-based */
    char removed_url[MAX_URL_LEN];
    snprintf(removed_url, sizeof(removed_url), "%s", g_ctx.sources[index].url);

    /* Shift remaining entries */
    for (int i = index; i < g_ctx.source_count - 1; i++) {
        g_ctx.sources[i] = g_ctx.sources[i + 1];
    }
    g_ctx.source_count--;

    print_ok("已删除软件源");
    printf("  %s\n", removed_url);

    return sources_save();
}

int sources_list(void)
{
    if (g_ctx.source_count == 0) {
        print_info("当前没有配置任何软件源");
        printf("  使用 'spi sources add <URL> <发行版> <组件>' 添加软件源\n");
        return 0;
    }

    printf("\n");
    print_color(COLOR_BOLD, "  %-4s %-6s %-6s %-45s %-15s %s\n",
                "序号", "状态", "类型", "URL", "发行版", "组件");
    printf("  %-4s %-6s %-6s %-45s %-15s %s\n",
          "----", "------", "------",
          "---------------------------------------------",
          "-------", "------");

    for (int i = 0; i < g_ctx.source_count; i++) {
        SourceEntry *src = &g_ctx.sources[i];
        printf("  %-4d ", i + 1);
        print_color(src->enabled ? COLOR_GREEN : COLOR_RED, "%-6s",
                    src->enabled ? "启用" : "禁用");
        printf("%-6s ", src->type);
        printf("%-45s ", src->url);
        printf("%-15s ", src->dist);
        printf("%s\n", src->components);
    }

    printf("\n  共 %d 个软件源\n\n", g_ctx.source_count);
    return 0;
}

int sources_enable(int index, bool enable)
{
    if (index < 1 || index > g_ctx.source_count) {
        print_err("无效的源序号");
        printf("  有效范围: 1-%d\n", g_ctx.source_count);
        return -1;
    }

    g_ctx.sources[index - 1].enabled = enable;
    print_ok(enable ? "已启用软件源" : "已禁用软件源");
    printf("  %d: %s\n", index, g_ctx.sources[index - 1].url);

    return sources_save();
}
