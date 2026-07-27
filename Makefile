# =============================================================
# SPI - Shimokumo Package Installer
# Makefile for building, installing, and packaging
# =============================================================

CC       ?= gcc
# Cross-compilation support
# Usage: make CROSS=aarch64-linux-gnu-
CROSS   ?=
CC      := $(CROSS)gcc
CFLAGS   := -Wall -Wextra -Wpedantic -std=c99 -D_POSIX_C_SOURCE=200809L
LDFLAGS  :=
PREFIX   ?= /usr/local
BINDIR   ?= $(PREFIX)/bin
ETCDIR   ?= /etc
CACHEDIR ?= /var/cache
STATEDIR ?= /var/lib
LOGDIR   ?= /var/log

VERSION  := 1.0.0
PKG_NAME := spi
ARCH     ?= $(shell $(CC) -dumpmachine 2>/dev/null | cut -d- -f1)

# Source files
SRCDIR   := src
SOURCES  := $(wildcard $(SRCDIR)/*.c)
OBJECTS  := $(SOURCES:.c=.o)
TARGET   := $(PKG_NAME)

# Package directories for install
INSTALL_ETC   := $(DESTDIR)$(ETCDIR)/spi
INSTALL_CACHE := $(DESTDIR)$(CACHEDIR)/spi/packages
INSTALL_LIST  := $(DESTDIR)$(CACHEDIR)/spi/lists
INSTALL_STATE := $(DESTDIR)$(STATEDIR)/spi
INSTALL_LOG   := $(DESTDIR)$(LOGDIR)

# =============================================================
# Build targets
# =============================================================

.PHONY: all clean install uninstall dist zip deb ipk help

all: $(TARGET)
	@echo ""
	@echo "Build complete: $(TARGET) v$(VERSION)"

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^
	@echo "Linked: $@"

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<
	@echo "Compiled: $<"

# =============================================================
# Install / Uninstall
# =============================================================

install: $(TARGET)
	@echo "Installing SPI..."
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	install -d $(INSTALL_ETC)
	install -d $(INSTALL_CACHE)
	install -d $(INSTALL_LIST)
	install -d $(INSTALL_STATE)
	install -d $(INSTALL_LOG)
	@if [ ! -f $(INSTALL_ETC)/sources.list ]; then \
		install -m 644 conf/sources.list $(INSTALL_ETC)/sources.list; \
	fi
	@if [ ! -f $(INSTALL_ETC)/spi.conf ]; then \
		install -m 644 conf/spi.conf $(INSTALL_ETC)/spi.conf; \
	fi
	@touch $(INSTALL_STATE)/installed.db
	@echo "Install complete."

uninstall:
	@echo "Uninstalling SPI..."
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -rf $(INSTALL_ETC)
	rm -rf $(INSTALL_CACHE)
	rm -rf $(INSTALL_STATE)
	@echo "Uninstall complete."

# =============================================================
# Packaging
# =============================================================

dist: zip
	@echo "Distribution packages ready."

zip: clean all
	@echo "Creating source zip..."
	rm -rf /tmp/$(PKG_NAME)-$(VERSION)
	mkdir -p /tmp/$(PKG_NAME)-$(VERSION)/src
	mkdir -p /tmp/$(PKG_NAME)-$(VERSION)/conf
	mkdir -p /tmp/$(PKG_NAME)-$(VERSION)/docs
	mkdir -p /tmp/$(PKG_NAME)-$(VERSION)/scripts
	cp $(SRCDIR)/*.c /tmp/$(PKG_NAME)-$(VERSION)/src/
	cp $(SRCDIR)/*.h /tmp/$(PKG_NAME)-$(VERSION)/src/
	cp Makefile /tmp/$(PKG_NAME)-$(VERSION)/
	cp conf/* /tmp/$(PKG_NAME)-$(VERSION)/conf/
	cp scripts/* /tmp/$(PKG_NAME)-$(VERSION)/scripts/ 2>/dev/null || true
	cp docs/* /tmp/$(PKG_NAME)-$(VERSION)/docs/ 2>/dev/null || true
	cp README.md LICENSE CHANGELOG.md /tmp/$(PKG_NAME)-$(VERSION)/ 2>/dev/null || true
	cd /tmp && zip -r $(CURDIR)/$(PKG_NAME)-$(VERSION)-src.zip $(PKG_NAME)-$(VERSION)/
	rm -rf /tmp/$(PKG_NAME)-$(VERSION)
	@echo "Source zip: $(PKG_NAME)-$(VERSION)-src.zip"

deb: all
	@echo "Building Debian package..."
	@bash scripts/build_deb.sh "$(CURDIR)" "$(VERSION)" "amd64"
	@echo "Debian package build complete."

ipk: all
	@echo "Building ipk package..."
	@bash scripts/build_ipk.sh "$(CURDIR)" "$(VERSION)" "$(ARCH)"
	@echo "ipk package build complete."

# =============================================================
# Clean
# =============================================================

clean:
	rm -f $(OBJECTS)
	rm -f $(TARGET)
	@echo "Clean complete."

# =============================================================
# Help
# =============================================================

help:
	@echo ""
	@echo "SPI Makefile - Available targets:"
	@echo "  all         Build the spi binary"
	@echo "  clean       Remove build artifacts"
	@echo "  install     Install spi to system (PREFIX=$(PREFIX))"
	@echo "  uninstall   Remove spi from system"
	@echo "  zip         Create source zip archive"
	@echo "  deb         Build .deb package"
	@echo "  ipk         Build .ipk package (for opkg)"
	@echo "  dist        Build all distribution packages"
	@echo "  help        Show this help"
	@echo ""
	@echo "Variables:"
	@echo "  CC=$(CC)  CFLAGS=$(CFLAGS)  PREFIX=$(PREFIX)  DESTDIR=$(DESTDIR)"
	@echo "  CROSS=$(CROSS)  ARCH=$(ARCH)"
	@echo ""
	@echo "Cross-compilation example:"
	@echo "  make clean && make CROSS=aarch64-linux-gnu-"
	@echo ""
