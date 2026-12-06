#!/bin/sh
# Build the Cove browser for Linux from its source and put the .deb in this folder,
# where build.sh picks it up and installs it in the GOS image.
#
#   sudo packages/build-cove.sh [SOURCE]
#
# SOURCE is a local checkout of the Cove repository or a git URL
# (default: https://github.com/kanzd/GC-browser.git - private, so clone it
# yourself first if git on this machine has no access, and pass the folder).
#
# Cove uses castLabs' Electron (with Widevine for protected streaming); its own
# package.json and scripts/after-pack.js already handle the Linux build, so this
# is the same "electron-builder --linux deb" its CI runs. Needs Debian 13 with
# nodejs and npm (installed here if missing). Takes about 5 minutes.
set -e
export DEBIAN_FRONTEND=noninteractive
# Linux tools only (under WSL the Windows PATH would offer Windows node/npm).
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${1:-https://github.com/kanzd/GC-browser.git}
W=/var/tmp/cove-src

command -v npm >/dev/null || { apt-get update -qq; apt-get install -y -qq nodejs npm; }
apt-get install -y -qq fakeroot >/dev/null 2>&1 || true

rm -rf "$W"; mkdir -p "$W"
if [ -d "$SRC" ]; then
    # Copy without the parts the Linux build does not need (videos, website, git history).
    ( cd "$SRC" && tar --exclude=.git --exclude=node_modules --exclude=dist --exclude=video --exclude=website -cf - . ) | tar -xf - -C "$W"
else
    git clone --depth 1 "$SRC" "$W"
fi

cd "$W"
npm ci --no-audit --no-fund
npx electron-builder --linux deb --x64
rm -f "$HERE"/cove-browser_*.deb
cp dist/*.deb "$HERE/"
ls -la "$HERE"/cove-browser_*.deb
