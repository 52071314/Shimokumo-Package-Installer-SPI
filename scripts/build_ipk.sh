#!/bin/bash
# =============================================================
# build_ipk.sh - Build ipk (opkg) package for SPI
# Usage: bash build_ipk.sh <project_dir> <version> <arch>
# =============================================================
set -euo pipefail

PROJECT_DIR="${1:-.}"
VERSION="${2:-1.0.0}"
ARCH="${3:-aarch64}"
PKG_NAME="spi"

if [ ! -d "$PROJECT_DIR" ]; then
    echo "Error: Project directory not found: $PROJECT_DIR" >&2
    exit 1
fi

if [ ! -f "$PROJECT_DIR/spi" ]; then
    echo "Error: Binary not found. Please run 'make' first." >&2
    exit 1
fi

IPK_BUILD_DIR=$(mktemp -d)
trap 'rm -rf "$IPK_BUILD_DIR"' EXIT

echo "Building ${PKG_NAME}_${VERSION}_${ARCH}.ipk ..."

# ========== Create data.tar.gz ==========
DATA_DIR="$IPK_BUILD_DIR/data"
mkdir -p "$DATA_DIR/usr/bin"
mkdir -p "$DATA_DIR/etc/spi"
mkdir -p "$DATA_DIR/var/cache/spi/packages"
mkdir -p "$DATA_DIR/var/cache/spi/lists"
mkdir -p "$DATA_DIR/var/lib/spi"
mkdir -p "$DATA_DIR/var/log"

# Copy binary
cp "$PROJECT_DIR/spi" "$DATA_DIR/usr/bin/spi"
chmod 755 "$DATA_DIR/usr/bin/spi"

# Copy config files
if [ -f "$PROJECT_DIR/conf/sources.list" ]; then
    cp "$PROJECT_DIR/conf/sources.list" "$DATA_DIR/etc/spi/"
    chmod 644 "$DATA_DIR/etc/spi/sources.list"
fi
if [ -f "$PROJECT_DIR/conf/spi.conf" ]; then
    cp "$PROJECT_DIR/conf/spi.conf" "$DATA_DIR/etc/spi/"
    chmod 644 "$DATA_DIR/etc/spi/spi.conf"
fi

# Create empty database
touch "$DATA_DIR/var/lib/spi/installed.db"

# Install/removal scripts
mkdir -p "$DATA_DIR/control"

cat > "$DATA_DIR/control/postinst" << 'POSTINST_EOF'
#!/bin/sh
[ "${IPKG_NO_SCRIPT}" = "1" ] && exit 0
[ -d /var/cache/spi ] || mkdir -p /var/cache/spi/packages /var/cache/spi/lists
[ -d /var/lib/spi ] || mkdir -p /var/lib/spi
touch /var/lib/spi/installed.db
echo "SPI (Shimokumo Package Installer) installed successfully."
echo "Run 'spi init' to initialize, or 'spi --help' for usage."
exit 0
POSTINST_EOF
chmod 755 "$DATA_DIR/control/postinst"

cat > "$DATA_DIR/control/prerm" << 'PRERM_EOF'
#!/bin/sh
[ "${IPKG_NO_SCRIPT}" = "1" ] && exit 0
exit 0
PRERM_EOF
chmod 755 "$DATA_DIR/control/prerm"

cat > "$DATA_DIR/control/postrm" << 'POSTRM_EOF'
#!/bin/sh
[ "${IPKG_NO_SCRIPT}" = "1" ] && exit 0
exit 0
POSTRM_EOF
chmod 755 "$DATA_DIR/control/postrm"

# Build data.tar.gz
cd "$DATA_DIR"
tar czf "$IPK_BUILD_DIR/data.tar.gz" ./
cd - > /dev/null

# ========== Create control.tar.gz ==========
CONTROL_DIR="$IPK_BUILD_DIR/control"
mkdir -p "$CONTROL_DIR"

cat > "$CONTROL_DIR/control" << EOF
Package: ${PKG_NAME}
Version: ${VERSION}
Depends: wget, dpkg
Source: package/spi
SourceName: ${PKG_NAME}
License: MIT
Section: admin
Architecture: ${ARCH}
Installed-Size: $(du -s "$DATA_DIR" | cut -f1)
Description: Shimokumo Package Installer
 SPI is a lightweight Linux package manager written in C.
 It supports custom sources.list with multiple mirrors,
 network downloading, software source updates and
 package installation via dpkg/opkg.
 .
 Features:
  - Custom sources.list management
  - Package search, install, remove
  - Cache management
  - Colorized terminal output
  - aarch64/ARM64 native support
Maintainer: Shimokumo Project <spi@localhost>
EOF

# Copy maintainer scripts into control dir for control.tar.gz
cp "$DATA_DIR/control/postinst" "$CONTROL_DIR/postinst"
cp "$DATA_DIR/control/prerm" "$CONTROL_DIR/prerm"
cp "$DATA_DIR/control/postrm" "$CONTROL_DIR/postrm"

cd "$CONTROL_DIR"
tar czf "$IPK_BUILD_DIR/control.tar.gz" ./
cd - > /dev/null

# ========== Build .ipk (which is just a tar.gz of control + data) ==========
cd "$IPK_BUILD_DIR"
tar czf "$PROJECT_DIR/${PKG_NAME}_${VERSION}_${ARCH}.ipk" ./control.tar.gz ./data.tar.gz
cd - > /dev/null

echo ""
echo "Build complete: $PROJECT_DIR/${PKG_NAME}_${VERSION}_${ARCH}.ipk"
echo ""
echo "Install methods:"
echo "  Via opkg:  opkg install ${PKG_NAME}_${VERSION}_${ARCH}.ipk"
echo "  Via dpkg:  dpkg -i ${PKG_NAME}_${VERSION}_${ARCH}.ipk"
echo "  Via tar:   tar xzf ${PKG_NAME}_${VERSION}_${ARCH}.ipk -C / && spi init"
echo ""
