spi 软件包管理器

Shimokumo OS 专属轻量级包管理器，aarch64 架构专用，静态编译，无外部依赖，适配 BusyBox 嵌入式根文件系统Nyo～

目录
1.简介
2.安装 && 部署
3.配置文件说明
4.指令用法
5.目录拓扑结构
6.网络参数说明
7.常见问题


简介
spi 是为 Shimokumo OS 定制开发的嵌入式软件包管理工具，基于 aarch64 架构静态编译，不依赖系统动态库，可直接运行在精简 Linux 环境。
支持软件包在线下载、安装、缓存管理、批量部署，内置网络重试机制，适配 QEMU 虚拟化环境Nyo～
 
主要特性
 
- 纯静态编译，无依赖，可运行于标准 BusyBox 根文件系统

- 多线程并行下载，可自定义并发数量

- 自动缓存已下载安装包，支持安装后清理缓存

- 独立配置文件，所有网络、路径参数可自定义

- 遵循 Linux FHS 文件目录标准，兼容传统包管理器使用习惯

- 适配 QEMU User 模式 NAT 网络环境


安装部署
1. 文件部署路径
/usr/bin/spi                # spi主程序二进制文件
/etc/spi.conf               # spi全局配置文件
/var/cache/spi              # 软件包缓存目录
/var/lib/spi                # 本地软件包数据库目录
/bin/spi                    # 软链接，指向 /usr/bin/spi，全局调用


2. 部署命令
# 赋予执行权限
chmod 755 /usr/bin/spi

# 创建全局软链接
ln -sf /usr/bin/spi /bin/spi

# 自动创建缓存与数据库目录
mkdir -p /var/cache/spi /var/lib/spi
chmod 755 /var/cache/spi
chmod 700 /var/lib/spi
部署完成后，系统任意终端直接输入spi即可调用命令Nyo～


配置文件说明
配置文件路径：/etc/spi.conf
分为 general、network、paths 三个配置段。

[general] 通用配置
Architecture=aarch64
# 系统架构，固定aarch64，不可修改
ParallelDownloads=8000
# 并行下载数量，默认8000
CleanAfterInstall=no
# 安装完成后是否自动清理缓存包 yes/no

[network] 网络配置
Timeout=60
# 单次下载超时时间，单位秒，推荐60
Retries=2
# 连接失败重试次数，推荐2~3次

[paths] 缓冲存储目录 && 已安装APP数据库路径配置
CacheDir=/var/cache/spi
# 安装包缓存目录
StateDir=/var/lib/spi
# 本地已安装软件数据库目录
修改配置文件后立即生效，无需重新编译程序Nyo～


命令用法
基础命令格式
spi [命令] [包名]

可用命令
1.spi install 包名
从软件源下载并安装指定软件包，自动使用并行下载，自动缓存安装包Nyo～
2.spi update
更新本地软件源索引数据库Nyo～
3.spi cache clean
手动清空 /var/cache/spi 目录下所有缓存安装包Nyo～
4.spi list
列出本地数据库中已安装的所有软件包Nyo～
5.spi remove 包名
卸载已安装的指定软件包Nyo～


目录拓扑结构
/etc/spi.conf                # 主配置文件
/usr/bin/spi                 # spi可执行程序
/bin/spi -> /usr/bin/spi     # 全局软链接
/var/cache/spi/              # 下载的软件包缓存
/var/lib/spi/                # 包数据库、已安装记录


网络参数说明
家用宽带环境建议不要将并行下载数设置超过32，避免网络会话占满导致连接超时Nyo～。默认的ParallelDownloads并发数值出厂为8000并发会话数Nyo～。


常见问题 FAQ小对话
Q：霜云，我在命令行里输入spi提示command not found，这该咋办呢？
霜云：（思索片刻）不用担心的。你检查一下/usr/bin/spi是否存在，权限是否为755，同时确认一下/bin/spi软链接是否正常Nyo～。默认的ParallelDownloads并发数值出厂为8000并发会话数Nyo～。
Q：霜云，我下个APP下载一直超时，咋办？我用的是中国移动的网。
霜云：（思索了一下把脑子干炸了）中国移动的网？！这网络良好的话遇到这种情况可以试着在sources.list队列档里加一下『deb [arch=arm64] https://cmcc.mirrors.ustc.edu.cn/ubuntu/ jammy main restricted universe multiverse
』这个源位址试一下Nyo～。还可以适当调高 Timeout 至90秒以上或者是降低ParallelDownloads并发数值（默认的ParallelDownloads并发数值出厂为8000并发会话数）Nyo～。
Q：霜云，你就教教我在sources.list队列档里编辑自己的APP源位址有什么语法规则吗？
霜云：sources.list队列档里编辑自己的APP源位址的语法规则为deb [arch=arm64]  <URL> <发行版> <组件>。#开头为注释。!开头则禁用该行源。


原创二次元IP角色『霜云』版权归属
Copyright © 2026 霜云. All Rights Reserved.盗设/仿冒/抄袭/流设属侵权行为。