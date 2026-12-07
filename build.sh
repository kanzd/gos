#!/bin/bash
# =============================================================================
#  Build the GOS installable live ISO.
#
#  Run on Debian 13 (trixie) - natively, in WSL, or in Docker:
#      sudo ./build.sh
#  Output: out/gos-1.0-amd64.hybrid.iso  (boots from USB/DVD on BIOS and UEFI PCs)
#
#  Environment variables:
#      (Cove: packages/cove-browser_*.deb, built from source by packages/build-cove.sh, is used
#       when present; otherwise the Windows installer below is unpacked onto Linux Electron.)
#      COVE_INSTALLER   path to the Cove Windows installer (default: ./Cove Setup*.exe)
#      COVE_URL         download the Cove installer from this URL instead
#      BUILD_DIR        working directory on a Linux filesystem (default /var/tmp/gos-build)
# =============================================================================
set -euo pipefail

SRC="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${BUILD_DIR:-/var/tmp/gos-build}"
OUT="$SRC/out"

if [ "$(id -u)" -ne 0 ]; then
    exec sudo --preserve-env=COVE_INSTALLER,COVE_URL,BUILD_DIR "$0" "$@"
fi

say() { printf '\n\033[1;34m==> %s\033[0m\n' "$*"; }

say "Checking build tools"
# The final ISO stages run on the build host (--build-with-chroot false), so it needs these tools.
TOOLS="live-build debootstrap squashfs-tools xorriso grub-pc-bin grub-efi-amd64-bin grub-efi-ia32-bin
       mtools dosfstools syslinux syslinux-common syslinux-utils isolinux librsvg2-bin zstd rsync curl dctrl-tools apt-utils"
# shellcheck disable=SC2086
if ! dpkg -s $TOOLS >/dev/null 2>&1; then
    apt-get update
    DEBIAN_FRONTEND=noninteractive apt-get install -y $TOOLS
fi
if [ ! -e /usr/share/debootstrap/scripts/trixie ]; then
    echo "Your debootstrap does not know Debian 13 (trixie). Build on Debian 13 or use ./build-in-docker.sh." >&2
    exit 1
fi

say "Preparing build directory $BUILD_DIR"
# Keep live-build's package download cache between builds: rebuilds are much faster.
[ -d "$BUILD_DIR/cache" ] && mv "$BUILD_DIR/cache" "$BUILD_DIR.cache"
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
[ -d "$BUILD_DIR.cache" ] && mv "$BUILD_DIR.cache" "$BUILD_DIR/cache"
cp -a "$SRC/distro/." "$BUILD_DIR/"
# Windows checkouts may have CRLF line endings: scripts must be LF.
find "$BUILD_DIR" -type f \( -name '*.hook.*' -o -path '*/auto/*' -o -path '*/usr/bin/*' -o -path '*/usr/lib/gos/*' \) \
    -exec sed -i 's/\r$//' {} +
chmod +x "$BUILD_DIR"/auto/* "$BUILD_DIR"/config/hooks/normal/* "$BUILD_DIR"/config/includes.chroot/usr/bin/* \
         "$BUILD_DIR"/config/includes.chroot/etc/initramfs-tools/hooks/*

COVE_DST="$BUILD_DIR/config/includes.chroot/opt/gos/cove/CoveSetup.exe"
COVE_DEB=$(ls "$SRC"/packages/cove-browser_*.deb 2>/dev/null | head -n 1 || true)
if [ -n "$COVE_DEB" ]; then
    # Best case: Cove built for Linux from its source (packages/build-cove.sh).
    say "Cove: using the Linux build $(basename "$COVE_DEB")"
else
say "Adding the Cove browser installer (no Linux build in packages/ - see packages/build-cove.sh)"
mkdir -p "$(dirname "$COVE_DST")"
if [ -n "${COVE_URL:-}" ]; then
    curl -fL "$COVE_URL" -o "$COVE_DST"
else
    COVE="${COVE_INSTALLER:-$(ls "$SRC"/Cove*Setup*.exe 2>/dev/null | head -n 1 || true)}"
    if [ -n "$COVE" ] && [ -f "$COVE" ]; then
        cp "$COVE" "$COVE_DST"
        echo "Using $COVE"
    else
        echo "WARNING: no Cove installer found - GOS will use Firefox as the browser."
        rmdir -p "$(dirname "$COVE_DST")" 2>/dev/null || true
    fi
fi

ELECTRON_VERSION="${ELECTRON_VERSION:-45.2.1}"
say "Adding the Linux runtime for Cove (Electron $ELECTRON_VERSION)"
# Cove is an Electron app: GOS runs it natively on the Linux build of the same Electron.
EZIP="electron-v$ELECTRON_VERSION-linux-x64.zip"
CACHE=/var/tmp/gos-cache
if [ -f "$COVE_DST" ]; then
    mkdir -p "$CACHE"
    BASE="https://github.com/electron/electron/releases/download/v$ELECTRON_VERSION"
    [ -f "$CACHE/SHASUMS256-$ELECTRON_VERSION.txt" ] || curl -fsSL "$BASE/SHASUMS256.txt" -o "$CACHE/SHASUMS256-$ELECTRON_VERSION.txt" || true
    [ -f "$CACHE/$EZIP" ] || curl -fL "$BASE/$EZIP" -o "$CACHE/$EZIP" || true
    WANT=$(grep " \*$EZIP\$" "$CACHE/SHASUMS256-$ELECTRON_VERSION.txt" 2>/dev/null | cut -d' ' -f1 || true)
    if [ -n "$WANT" ] && [ -f "$CACHE/$EZIP" ] && echo "$WANT  $CACHE/$EZIP" | sha256sum -c --quiet; then
        cp "$CACHE/$EZIP" "$(dirname "$COVE_DST")/electron-linux-x64.zip"
        echo "Electron $ELECTRON_VERSION verified"
    else
        echo "WARNING: could not get a verified Electron download - Cove will run through Wine."
        rm -f "$CACHE/$EZIP"
    fi
fi
fi   # no Linux build of Cove

say "Adding locally built packages"
# Patched Debian packages (the Plank dock without the active-window highlight),
# built by packages/build-packages.sh. live-build installs debs from config/packages.chroot.
if ls "$SRC"/packages/*.deb >/dev/null 2>&1; then
    mkdir -p "$BUILD_DIR/config/packages.chroot"
    cp "$SRC"/packages/*.deb "$BUILD_DIR/config/packages.chroot/"
fi

say "Configuring live-build"
cd "$BUILD_DIR"
lb config

say "Building GOS (this takes 20-60 minutes and downloads about 2 GB)"
if ! lb build; then
    echo "BUILD FAILED: live-build reported an error - see the log above." >&2
    exit 1
fi

mkdir -p "$OUT"
ISO=$(ls -1 "$BUILD_DIR"/*.iso 2>/dev/null | head -n 1 || true)
if [ -z "$ISO" ]; then echo "BUILD FAILED: no ISO was produced - see the log above." >&2; exit 1; fi
cp "$ISO" "$OUT/"
( cd "$OUT" && sha256sum "$(basename "$ISO")" > "$(basename "$ISO").sha256" )
say "Done: $OUT/$(basename "$ISO")"
