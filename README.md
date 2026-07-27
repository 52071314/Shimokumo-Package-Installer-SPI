# SPI - Shimokumo Package Installer

SPI is a lightweight Linux package manager written in C. It supports custom
software sources (`sources.list`), network downloading, software source
updates, and package installation via `dpkg`.

## Features

- Custom sources.list with multiple mirrors and distributions
- Source management: add, remove, enable, disable
- Software source index update
- Package search, install, remove
- Package information display
- Cache management
- Colorized terminal output
- Lock-based concurrency protection

## Requirements

- Linux (Debian/Ubuntu or derivatives with dpkg)
- GCC or compatible C compiler
- wget or curl for network downloads
- dpkg for package installation
- root/sudo privileges for install/remove/update operations

## Building from Source

```bash
# Compile
make

# Install (requires sudo)
sudo make install

# Or build packages
make zip    # Source zip archive
make deb    # Debian .deb package
```

## Usage

```bash
# Initialize (first time only)
sudo spi init

# Manage sources
sudo spi sources list
sudo spi sources add http://archive.ubuntu.com/ubuntu jammy main
sudo spi sources add https://mirrors.tuna.tsinghua.edu.cn/ubuntu jammy main
sudo spi sources remove 3
sudo spi sources disable 2

# Update package index
sudo spi update

# Search packages
spi search vim
spi search nginx

# Install packages
sudo spi install vim curl wget
sudo spi install nginx

# Remove packages
sudo spi remove vim

# Show package info
spi show vim

# List installed packages
spi list

# Clean cache
sudo spi clean

# Help
spi --help
spi --version
```

## Configuration Files

| File | Description |
|------|-------------|
| `/etc/spi/sources.list` | Software sources list |
| `/etc/spi/spi.conf` | Main configuration |
| `/var/lib/spi/installed.db` | Installed packages database |
| `/var/cache/spi/lists/` | Cached package indices |
| `/var/cache/spi/packages/` | Cached package files |
| `/var/log/spi.log` | Log file |

## Project Structure

```
spi/
├── src/
│   ├── main.c       # Entry point and argument parsing
│   ├── spi.h       # Header with all declarations
│   ├── util.c       # Utility functions and output helpers
│   ├── config.c     # Configuration management
│   ├── sources.c    # Sources.list management
│   ├── pkgdb.c      # Package database operations
│   ├── network.c    # Network download operations
│   ├── cmds.c       # Command implementations
│   └── log.c        # Logging subsystem
├── conf/
│   ├── sources.list # Default sources template
│   └── spi.conf    # Default configuration
├── docs/
├── scripts/
│   └── build_deb.sh # Debian package build script
├── Makefile
├── README.md
├── LICENSE
└── CHANGELOG.md
```

## License

MIT License - Copyright (c) 2026 Shimokumo Project
