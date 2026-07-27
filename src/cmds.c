/**
 * cmds.c - Package management commands for SPI
 * 
 * Implements: init, update, install, remove, search, list, show, sources, clean
 */

#include "spi.h"

/* ========== Command: init ========== */
int cmd_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    printf(COLOR_BOLD "正在初始化 SPI 包管理器..." COLOR_RESET "\n\n");

    if (ensure_dirs() != 0) {
        print_err("创建必要目录失败（请使用 sudo 运行）");
        return 1;
    }
    print_ok("目录结构已创建");

    if (config_init_default() != 0) {
        print_err("创建配置文件失败");
        return 1;
    }

    /* Create empty database */
    FILE *fp = fopen(SPI_STATE_DB, "w");
    if (fp) {
        fprintf(fp, "# SPI Installed Package Database\n");
        fprintf(fp, "# Format: NAME|VERSION|DATE|STATUS\n\n");
        fclose(fp);
        print_ok("软件包数据库已创建");
    }

    printf("\n");
    print_ok("SPI 初始化完成！");
    printf("\n下一步:\n");
    printf("  1. 编辑软件源: sudo spi sources add <URL> <发行版> <组件>\n");
    printf("  2. 更新索引:   sudo spi update\n");
    printf("  3. 搜索软件:   spi search <关键词>\n");
    printf("  4. 安装软件:   sudo spi install <软件包名>\n");
    printf("  (也可通过 opkg install spi 安装)\n");
    printf("\n");

    return 0;
}

/* ========== Command: update ========== */
int cmd_update(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    printf(COLOR_BOLD "正在更新软件源索引..." COLOR_RESET "\n\n");

    if (sources_load() != 0) {
        print_err("加载软件源列表失败");
        printf("  请先运行: spi init\n");
        return 1;
    }

    if (g_ctx.source_count == 0) {
        print_warn("没有启用的软件源");
        printf("  使用 'spi sources add <URL> <发行版> <组件>' 添加软件源\n");
        return 1;
    }

    int total = g_ctx.source_count;
    int success = 0;
    int failed = 0;

    for (int i = 0; i < g_ctx.source_count; i++) {
        SourceEntry *src = &g_ctx.sources[i];

        if (!src->enabled) {
            print_info("跳过已禁用的源");
            printf("  %s\n", src->url);
            continue;
        }

        print_step(i + 1, total, "正在获取: %s %s", src->dist, src->components);
        printf("    URL: %s\n", src->url);

        /* Construct the Packages index URL */
        char index_url[MAX_PATH_LEN];
        char components[MAX_PKG_NAME];
        snprintf(components, sizeof(components), "%s", src->components);

        /* Parse first component */
        char *first_comp = strtok(components, " ");
        if (!first_comp) first_comp = (char *)"main";

        snprintf(index_url, sizeof(index_url),
                 "%.2048s/dists/%.255s/%.255s/binary-amd64/Packages.gz",
                 src->url, src->dist, first_comp);

        /* Save to cache */
        char cache_path[MAX_PATH_LEN];
        char safe_name[MAX_PATH_LEN];
        /* Create a safe filename from URL */
        const char *url_start = src->url;
        if (strncmp(url_start, "http://", 7) == 0) url_start += 7;
        else if (strncmp(url_start, "https://", 8) == 0) url_start += 8;

        snprintf(safe_name, sizeof(safe_name), "%.1024s_%.255s_%.255s.list",
                 url_start, src->dist, first_comp);

        /* Replace slashes with underscores */
        for (char *p = safe_name; *p; p++) {
            if (*p == '/' || *p == ':') *p = '_';
        }

        snprintf(cache_path, sizeof(cache_path), "%s/%s", SPI_CACHE_LIST, safe_name);

        if (net_download(index_url, cache_path, true) == 0) {
            /* Decompress gz file */
            char cmd[MAX_LINE_LEN];
            snprintf(cmd, sizeof(cmd), "gunzip -f '%s' 2>/dev/null", cache_path);
            system(cmd);
            success++;
            print_ok("成功");
        } else {
            /* Try non-gz version */
            snprintf(index_url, sizeof(index_url),
                     "%.2048s/dists/%.255s/%.255s/binary-amd64/Packages",
                     src->url, src->dist, first_comp);
            if (net_download(index_url, cache_path, true) == 0) {
                success++;
                print_ok("成功");
            } else {
                failed++;
                print_err("失败");
                printf("    无法获取索引文件\n");
            }
        }
    }

    printf("\n");
    printf(COLOR_BOLD "更新完成:" COLOR_RESET);
    print_color(COLOR_GREEN, " %d 成功", success);
    if (failed > 0) {
        print_color(COLOR_RED, ", %d 失败", failed);
    }
    printf("\n\n");

    return (failed > 0) ? 1 : 0;
}

/* ========== Command: install ========== */
int cmd_install(int argc, char **argv)
{
    if (argc < 3) {
        print_err("请指定要安装的软件包");
        printf("  用法: spi install <软件包> [软件包2] ...\n");
        return 1;
    }

    printf(COLOR_BOLD "正在安装软件包..." COLOR_RESET "\n\n");

    /* Check for dpkg */
    if (system("which dpkg > /dev/null 2>&1") != 0) {
        print_err("未找到 dpkg，无法安装软件包");
        printf("  dpkg 是 Debian/Ubuntu 系统的包管理工具\n");
        return 1;
    }

    int total = argc - 2;
    int success = 0;
    int failed = 0;

    /* Load sources for reference */
    sources_load();

    for (int i = 2; i < argc; i++) {
        const char *pkg_name = argv[i];

        print_step(i - 1, total, "正在安装: %s", pkg_name);

        /* Check if already installed */
        pkgdb_load();
        if (pkgdb_find(pkg_name)) {
            print_warn("软件包已安装");
            printf("  %s (已存在)\n", pkg_name);
            printf("  使用 --reinstall 重新安装\n");
            success++;
            continue;
        }

        /* Try to download with apt-get first (system package) */
        char cmd[MAX_LINE_LEN * 2];
        snprintf(cmd, sizeof(cmd), "apt-get install -y %s 2>&1", pkg_name);

        print_info("尝试通过系统包管理器安装...");
        if (g_ctx.verbose) {
            printf("    执行: %s\n", cmd);
        }

        int ret = system(cmd);

        if (ret == 0) {
            /* Record in our database */
            char ver_cmd[MAX_LINE_LEN];
            char ver_buf[MAX_PKG_NAME] = {0};

            snprintf(ver_cmd, sizeof(ver_cmd),
                     "dpkg-query -W -f='%%V' %s 2>/dev/null", pkg_name);
            FILE *vp = popen(ver_cmd, "r");
            if (vp && fgets(ver_buf, sizeof(ver_buf), vp)) {
                trim_whitespace(ver_buf);
            }
            if (vp) pclose(vp);

            PackageInfo pkg;
            memset(&pkg, 0, sizeof(pkg));
            snprintf(pkg.name, sizeof(pkg.name), "%s", pkg_name);
            snprintf(pkg.version, sizeof(pkg.version), "%s",
                     ver_buf[0] ? ver_buf : "unknown");

            pkgdb_load();
            pkgdb_add(&pkg);
            pkgdb_save();

            print_ok("安装成功");
            printf("    %s %s\n", pkg.name, pkg.version);
            success++;
        } else {
            failed++;
            print_err("安装失败");
            printf("    %s\n", pkg_name);
            printf("    可能的原因: 软件包不存在、源未更新或依赖冲突\n");
        }
    }

    printf("\n");
    printf(COLOR_BOLD "安装摘要:" COLOR_RESET);
    print_color(COLOR_GREEN, " %d 成功", success);
    if (failed > 0) {
        print_color(COLOR_RED, ", %d 失败", failed);
    }
    printf("\n\n");

    return (failed > 0) ? 1 : 0;
}

/* ========== Command: remove ========== */
int cmd_remove(int argc, char **argv)
{
    if (argc < 3) {
        print_err("请指定要卸载的软件包");
        printf("  用法: spi remove <软件包> [软件包2] ...\n");
        return 1;
    }

    printf(COLOR_BOLD "正在卸载软件包..." COLOR_RESET "\n\n");

    int total = argc - 2;
    int success = 0;
    int failed = 0;

    for (int i = 2; i < argc; i++) {
        const char *pkg_name = argv[i];
        print_step(i - 1, total, "正在卸载: %s", pkg_name);

        /* Confirm if not assume-yes */
        if (!g_ctx.assume_yes) {
            printf("  确认卸载 %s? [y/N] ", pkg_name);
            fflush(stdout);
            char confirm[8];
            if (fgets(confirm, sizeof(confirm), stdin)) {
                if (confirm[0] != 'y' && confirm[0] != 'Y') {
                    print_info("已取消");
                    continue;
                }
            }
        }

        char cmd[MAX_LINE_LEN];
        snprintf(cmd, sizeof(cmd), "dpkg --remove %s 2>&1", pkg_name);

        int ret = system(cmd);
        if (ret == 0) {
            pkgdb_load();
            pkgdb_remove(pkg_name);
            pkgdb_save();

            print_ok("卸载成功");
            printf("    %s\n", pkg_name);
            success++;
        } else {
            failed++;
            print_err("卸载失败");
            printf("    %s\n", pkg_name);
        }
    }

    printf("\n");
    printf(COLOR_BOLD "卸载摘要:" COLOR_RESET);
    print_color(COLOR_GREEN, " %d 成功", success);
    if (failed > 0) {
        print_color(COLOR_RED, ", %d 失败", failed);
    }
    printf("\n\n");

    return (failed > 0) ? 1 : 0;
}

/* ========== Command: search ========== */
int cmd_search(int argc, char **argv)
{
    if (argc < 3) {
        print_err("请指定搜索关键词");
        printf("  用法: spi search <关键词>\n");
        return 1;
    }

    const char *keyword = argv[2];
    printf(COLOR_BOLD "正在搜索: %s" COLOR_RESET "\n\n", keyword);

    /* Search using apt-cache */
    char cmd[MAX_LINE_LEN * 2];
    snprintf(cmd, sizeof(cmd), "apt-cache search %s 2>/dev/null", keyword);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        print_err("搜索失败");
        return 1;
    }

    int count = 0;
    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp)) {
        trim_whitespace(line);
        if (*line == '\0') continue;

        count++;

        /* Highlight the keyword in output */
        printf("  ");
        char *p = line;
        while (*p) {
            if (strncasecmp(p, keyword, strlen(keyword)) == 0) {
                print_color(COLOR_RED, "%.*s", (int)strlen(keyword), p);
                p += strlen(keyword);
            } else {
                putchar(*p);
                p++;
            }
        }
        putchar('\n');

        if (count >= 50 && !g_ctx.verbose) {
            printf("  ... (更多结果，使用 -v 查看全部)\n");
            break;
        }
    }

    pclose(fp);

    if (count == 0) {
        print_info("未找到匹配的软件包");
    } else {
        printf("\n  共找到 %d 个匹配结果\n", count);
    }
    printf("\n");

    return 0;
}

/* ========== Command: list ========== */
int cmd_list(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    printf(COLOR_BOLD "已安装的软件包:" COLOR_RESET "\n");

    pkgdb_load();

    /* Also show dpkg packages for complete list */
    char cmd[MAX_LINE_LEN];
    snprintf(cmd, sizeof(cmd), "dpkg-query -W --showformat='%%s|%%v|%%~30s|%%s\n' 2>/dev/null | head -100");

    printf("\n");
    print_color(COLOR_BOLD, "  %-35s %-20s %-20s %s\n",
                "软件包", "版本", "架构", "描述");
    printf("  %-35s %-20s %-20s %s\n",
          "-----------------------------------", "--------------------",
          "--------------------", "--------------------");

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        print_err("无法获取软件包列表");
        return 1;
    }

    int count = 0;
    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        trim_whitespace(line);
        if (*line == '\0' || *line == '|') continue;

        char name[MAX_PKG_NAME] = {0};
        char version[MAX_PKG_NAME] = {0};
        char arch[MAX_PKG_NAME] = {0};

        char *saveptr = NULL;
        char *tok = strtok_r(line, "|", &saveptr);
        if (tok) snprintf(name, sizeof(name), "%s", tok);
        tok = strtok_r(NULL, "|", &saveptr);
        if (tok) snprintf(version, sizeof(version), "%s", tok);
        /* Skip architecture, it's embedded in dpkg output format */

        printf("  %-35s %-20s %-20s\n", name, version, arch);
        count++;
    }

    pclose(fp);

    /* Also list our tracked packages */
    pkgdb_load();
    int tracked = 0;
    for (int i = 0; i < g_ctx.package_count; i++) {
        if (g_ctx.packages[i] && g_ctx.packages[i]->installed) {
            tracked++;
        }
    }

    printf("\n  系统软件包: %d, SPI追踪: %d\n\n", count, tracked);
    return 0;
}

/* ========== Command: show ========== */
int cmd_show(int argc, char **argv)
{
    if (argc < 3) {
        print_err("请指定软件包名称");
        printf("  用法: spi show <软件包>\n");
        return 1;
    }

    const char *pkg_name = argv[2];
    char cmd[MAX_LINE_LEN];

    /* Show package info using apt-cache show */
    snprintf(cmd, sizeof(cmd), "apt-cache show %s 2>/dev/null", pkg_name);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        print_err("无法获取软件包信息");
        return 1;
    }

    char line[MAX_LINE_LEN];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        trim_whitespace(line);
        if (*line == '\0') continue;

        if (strncmp(line, "Package:", 8) == 0) {
            if (found) break; /* Only show first match */
            found = 1;
        }

        if (found) {
            /* Colorize field names */
            char *colon = strchr(line, ':');
            if (colon && (colon - line) < 30) {
                printf("  ");
                print_color(COLOR_BOLD, "%.*s", (int)(colon - line), line);
                printf("%s\n", colon + 1);
            } else {
                printf("  %s\n", line);
            }
        }
    }

    pclose(fp);

    if (!found) {
        print_info("未找到软件包: %s", pkg_name);
        printf("  尝试运行 spi update 更新软件源索引\n");
        return 1;
    }

    printf("\n");

    /* Show installation status */
    snprintf(cmd, sizeof(cmd), "dpkg-query -W -f='%%s %%V %%S' %s 2>/dev/null", pkg_name);
    fp = popen(cmd, "r");
    if (fp) {
        char status[MAX_LINE_LEN];
        if (fgets(status, sizeof(status), fp)) {
            trim_whitespace(status);
            if (strstr(status, "not-installed") == NULL && strstr(status, "unknown") == NULL) {
                print_color(COLOR_GREEN, "  状态: 已安装 (%s)", status);
            } else {
                print_color(COLOR_YELLOW, "  状态: 未安装");
            }
        }
        pclose(fp);
    }

    printf("\n");
    return 0;
}

/* ========== Command: sources ========== */
int cmd_sources(int argc, char **argv)
{
    if (argc < 3) {
        print_err("请指定sources子命令");
        printf("  用法:\n");
        printf("    spi sources list\n");
        printf("    spi sources add <URL> <发行版> <组件> [类型]\n");
        printf("    spi sources remove <序号>\n");
        printf("    spi sources enable <序号>\n");
        printf("    spi sources disable <序号>\n");
        return 1;
    }

    const char *subcmd = argv[2];

    sources_load();

    if (strcmp(subcmd, "list") == 0) {
        return sources_list();
    } else if (strcmp(subcmd, "add") == 0) {
        if (argc < 6) {
            print_err("参数不足");
            printf("  用法: spi sources add <URL> <发行版> <组件> [deb|deb-src]\n");
            return 1;
        }
        const char *type = (argc >= 7) ? argv[6] : "deb";
        return sources_add(argv[3], argv[4], argv[5], type);
    } else if (strcmp(subcmd, "remove") == 0) {
        if (argc < 4) {
            print_err("请指定要删除的源序号");
            return 1;
        }
        int idx = atoi(argv[3]);
        return sources_remove(idx);
    } else if (strcmp(subcmd, "enable") == 0) {
        if (argc < 4) {
            print_err("请指定要启用的源序号");
            return 1;
        }
        int idx = atoi(argv[3]);
        return sources_enable(idx, true);
    } else if (strcmp(subcmd, "disable") == 0) {
        if (argc < 4) {
            print_err("请指定要禁用的源序号");
            return 1;
        }
        int idx = atoi(argv[3]);
        return sources_enable(idx, false);
    } else {
        print_err("未知子命令");
        printf("  可用: list, add, remove, enable, disable\n");
        return 1;
    }
}

/* ========== Command: clean ========== */
int cmd_clean(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    printf(COLOR_BOLD "正在清理缓存..." COLOR_RESET "\n\n");

    /* Clean package cache */
    char cmd[MAX_LINE_LEN];
    snprintf(cmd, sizeof(cmd), "rm -rf %s/* 2>/dev/null", SPI_CACHE_PKG);
    system(cmd);
    print_ok("已清理软件包缓存");

    /* Clean list cache */
    snprintf(cmd, sizeof(cmd), "rm -rf %s/* 2>/dev/null", SPI_CACHE_LIST);
    system(cmd);
    print_ok("已清理索引缓存");

    printf("\n");
    print_ok("缓存清理完成");
    printf("  释放路径: %s\n", SPI_CACHE_DIR);
    printf("\n");

    return 0;
}
