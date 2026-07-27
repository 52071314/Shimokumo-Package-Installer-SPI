/**
 * main.c - SPI Shimokumo Package Installer - Main Entry Point
 * 
 * A lightweight Linux package manager with custom sources.list support,
 * network download, software update and package installation capabilities.
 * 
 * Usage: spi <command> [options] [arguments]
 * 
 * Copyright (c) 2026 Shimokumo Project
 * Licensed under MIT License
 */

#include "spi.h"

/**
 * Parse command-line arguments and dispatch to appropriate command
 */
int parse_args(int argc, char **argv)
{
    if (argc < 2) {
        print_usage();
        return 0;
    }

    const char *cmd = argv[1];

    /* Parse global options */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            g_ctx.verbose = true;
            log_set_level(LOG_DEBUG);
        } else if (strcmp(argv[i], "--no-color") == 0) {
            g_ctx.no_color = true;
        } else if (strcmp(argv[i], "-y") == 0 || strcmp(argv[i], "--yes") == 0) {
            g_ctx.assume_yes = true;
        }
    }

    /* Version & Help */
    if (strcmp(cmd, "-h") == 0 || strcmp(cmd, "--help") == 0) {
        print_usage();
        return 0;
    }
    if (strcmp(cmd, "-V") == 0 || strcmp(cmd, "--version") == 0) {
        print_version();
        return 0;
    }

    /* Command dispatch */
    if (strcmp(cmd, "init") == 0) {
        return cmd_init(argc, argv);
    }
    else if (strcmp(cmd, "update") == 0) {
        return cmd_update(argc, argv);
    }
    else if (strcmp(cmd, "install") == 0 || strcmp(cmd, "add") == 0) {
        return cmd_install(argc, argv);
    }
    else if (strcmp(cmd, "remove") == 0 || strcmp(cmd, "uninstall") == 0 ||
             strcmp(cmd, "del") == 0 || strcmp(cmd, "rm") == 0) {
        return cmd_remove(argc, argv);
    }
    else if (strcmp(cmd, "search") == 0 || strcmp(cmd, "find") == 0) {
        return cmd_search(argc, argv);
    }
    else if (strcmp(cmd, "list") == 0 || strcmp(cmd, "ls") == 0) {
        return cmd_list(argc, argv);
    }
    else if (strcmp(cmd, "show") == 0 || strcmp(cmd, "info") == 0) {
        return cmd_show(argc, argv);
    }
    else if (strcmp(cmd, "sources") == 0 || strcmp(cmd, "repo") == 0 ||
             strcmp(cmd, "repos") == 0) {
        return cmd_sources(argc, argv);
    }
    else if (strcmp(cmd, "clean") == 0 || strcmp(cmd, "clear") == 0) {
        return cmd_clean(argc, argv);
    }
    else {
        print_err("未知命令");
        printf("  '%s'\n\n", cmd);
        print_usage();
        return 1;
    }
}

int main(int argc, char *argv[])
{
    /* Initialize logging */
    log_init();

    /* Load configuration */
    config_load();

    log_msg(LOG_INFO, "SPI v" SPI_VERSION " 启动");

    /* Acquire lock for commands that modify state */
    if (argc >= 2) {
        const char *cmd = argv[1];
        if (strcmp(cmd, "init") == 0 || strcmp(cmd, "update") == 0 ||
            strcmp(cmd, "install") == 0 || strcmp(cmd, "remove") == 0 ||
            strcmp(cmd, "sources") == 0 || strcmp(cmd, "clean") == 0) {
            if (geteuid() != 0) {
                printf(COLOR_YELLOW "警告: 部分 操作需要root权限" COLOR_RESET "\n");
                printf("  建议使用 sudo 运行此命令\n\n");
            }

            if (acquire_lock() != 0) {
                return 1;
            }
        }
    }

    /* Parse and execute command */
    int ret = parse_args(argc, argv);

    /* Release lock */
    release_lock();

    /* Close logging */
    log_close();

    return ret;
}
