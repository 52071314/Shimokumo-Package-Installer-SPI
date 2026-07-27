# SPI Changelog

## [1.0.0] - 2026-07-25

### Added
- Initial release of SPI (Shimokumo Package Installer) package manager
- Custom sources.list support with multiple sources
- Source management (add, remove, enable, disable)
- Software source index update via network download
- Package search using apt-cache backend
- Package install/remove via dpkg backend
- Package information display
- Installed packages list
- Cache management (clean)
- Colorized terminal output
- Logging subsystem (/var/log/spi.log)
- Lock-based concurrency protection
- Default configuration with Ubuntu, Debian, Tsinghua, Aliyun mirrors
- Makefile with build, install, zip, and deb targets
- Debian package (.deb) build support
