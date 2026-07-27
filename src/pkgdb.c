/**
 * pkgdb.c - Package database management for SPI
 */

#include "spi.h"

int pkgdb_load(void)
{
    /* Free previous data */
    for (int i = 0; i < g_ctx.package_count; i++) {
        if (g_ctx.packages[i]) {
            free(g_ctx.packages[i]);
            g_ctx.packages[i] = NULL;
        }
    }
    g_ctx.package_count = 0;

    FILE *fp = fopen(g_ctx.state_db, "r");
    if (!fp) {
        log_msg(LOG_INFO, "软件包数据库不存在: %s", g_ctx.state_db);
        return 0;
    }

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        char *trimmed = trim_whitespace(line);
        if (*trimmed == '\0' || *trimmed == '#') continue;

        /* Format: NAME|VERSION|DATE|STATUS */
        char *saveptr = NULL;
        char *name = strtok_r(trimmed, "|", &saveptr);
        if (!name) continue;

        char *version = strtok_r(NULL, "|", &saveptr);
        char *date = strtok_r(NULL, "|", &saveptr);
        char *status = strtok_r(NULL, "|", &saveptr);

        if (g_ctx.package_count < MAX_LIST_LEN) {
            PackageInfo *pkg = calloc(1, sizeof(PackageInfo));
            if (!pkg) {
                log_msg(LOG_ERROR, "内存分配失败");
                fclose(fp);
                return -1;
            }

            snprintf(pkg->name, sizeof(pkg->name), "%s", name);
            snprintf(pkg->version, sizeof(pkg->version), "%s", version ? version : "unknown");
            snprintf(pkg->install_date, sizeof(pkg->install_date), "%s", date ? date : "unknown");
            snprintf(pkg->status, sizeof(pkg->status), "%s", status ? status : "installed");
            pkg->installed = true;

            g_ctx.packages[g_ctx.package_count] = pkg;
            g_ctx.package_count++;
        }
    }

    fclose(fp);
    log_msg(LOG_INFO, "已加载 %d 个已安装软件包记录", g_ctx.package_count);
    return 0;
}

int pkgdb_save(void)
{
    FILE *fp = fopen(g_ctx.state_db, "w");
    if (!fp) {
        log_msg(LOG_ERROR, "无法写入数据库: %s (%s)", g_ctx.state_db, strerror(errno));
        return -1;
    }

    fprintf(fp, "# SPI Installed Package Database\n");
    fprintf(fp, "# Format: NAME|VERSION|DATE|STATUS\n");
    fprintf(fp, "# Generated: %s\n\n", get_timestamp());

    for (int i = 0; i < g_ctx.package_count; i++) {
        PackageInfo *pkg = g_ctx.packages[i];
        if (pkg && pkg->installed) {
            fprintf(fp, "%s|%s|%s|%s\n",
                    pkg->name, pkg->version,
                    pkg->install_date, pkg->status);
        }
    }

    fclose(fp);
    log_msg(LOG_INFO, "已保存软件包数据库");
    return 0;
}

int pkgdb_add(const PackageInfo *pkg)
{
    /* Check if already exists */
    for (int i = 0; i < g_ctx.package_count; i++) {
        if (g_ctx.packages[i] && strcmp(g_ctx.packages[i]->name, pkg->name) == 0) {
            /* Update existing */
            snprintf(g_ctx.packages[i]->version, sizeof(g_ctx.packages[i]->version), "%s", pkg->version);
            snprintf(g_ctx.packages[i]->install_date, sizeof(g_ctx.packages[i]->install_date), "%s", get_timestamp());
            snprintf(g_ctx.packages[i]->status, sizeof(g_ctx.packages[i]->status), "%s", "install ok installed");
            g_ctx.packages[i]->installed = true;
            return 0;
        }
    }

    /* Add new entry */
    if (g_ctx.package_count >= MAX_LIST_LEN) {
        log_msg(LOG_ERROR, "软件包数量已达上限");
        return -1;
    }

    PackageInfo *new_pkg = calloc(1, sizeof(PackageInfo));
    if (!new_pkg) {
        log_msg(LOG_ERROR, "内存分配失败");
        return -1;
    }

    snprintf(new_pkg->name, sizeof(new_pkg->name), "%s", pkg->name);
    snprintf(new_pkg->version, sizeof(new_pkg->version), "%s", pkg->version);
    snprintf(new_pkg->install_date, sizeof(new_pkg->install_date), "%s", get_timestamp());
    snprintf(new_pkg->status, sizeof(new_pkg->status), "%s", "install ok installed");
    new_pkg->installed = true;

    g_ctx.packages[g_ctx.package_count] = new_pkg;
    g_ctx.package_count++;
    return 0;
}

int pkgdb_remove(const char *name)
{
    for (int i = 0; i < g_ctx.package_count; i++) {
        if (g_ctx.packages[i] && strcmp(g_ctx.packages[i]->name, name) == 0) {
            free(g_ctx.packages[i]);
            g_ctx.packages[i] = NULL;

            /* Shift remaining */
            for (int j = i; j < g_ctx.package_count - 1; j++) {
                g_ctx.packages[j] = g_ctx.packages[j + 1];
            }
            g_ctx.packages[g_ctx.package_count - 1] = NULL;
            g_ctx.package_count--;
            return 0;
        }
    }
    return -1;
}

InstalledPkg *pkgdb_find(const char *name)
{
    for (int i = 0; i < g_ctx.package_count; i++) {
        if (g_ctx.packages[i] && g_ctx.packages[i]->installed &&
            strcmp(g_ctx.packages[i]->name, name) == 0) {
            return (InstalledPkg *)g_ctx.packages[i];
        }
    }
    return NULL;
}

int pkgdb_list_installed(void)
{
    if (g_ctx.package_count == 0) {
        print_info("没有已安装的软件包");
        return 0;
    }

    printf("\n");
    print_color(COLOR_BOLD, "  %-30s %-20s %s\n", "软件包", "版本", "安装时间");
    printf("  %-30s %-20s %s\n",
          "------------------------------", "--------------------", "--------------------");

    for (int i = 0; i < g_ctx.package_count; i++) {
        PackageInfo *pkg = g_ctx.packages[i];
        if (pkg && pkg->installed) {
            printf("  %-30s %-20s %s\n",
                   pkg->name, pkg->version, pkg->install_date);
        }
    }

    printf("\n  共 %d 个已安装软件包\n\n", g_ctx.package_count);
    return 0;
}
