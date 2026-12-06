#!/bin/sh
# Build the patched Debian packages GOS ships (run as root on Debian 13, e.g. in WSL).
# Output: the .deb files in this folder, which build.sh adds to the image.
#
# plank 0.11.89-6+gos1: the Dock without the coloured block that Plank draws behind
# the focused app (macOS shows only the running dot). One-line change in
# lib/Drawing/DockTheme.vala: draw_active_glow() returns straight away.
set -e
export DEBIAN_FRONTEND=noninteractive
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/var/tmp/plank-src
grep -rqs '^deb-src\|^Types:.*deb-src' /etc/apt/sources.list /etc/apt/sources.list.d/ ||
    echo 'deb-src https://deb.debian.org/debian trixie main' > /etc/apt/sources.list.d/gos-src.list
apt-get update -qq
apt-get install -y -qq dpkg-dev devscripts >/dev/null
apt-get build-dep -y -qq plank >/dev/null
rm -rf "$WORK"; mkdir -p "$WORK"; cd "$WORK"
apt-get source -qq plank
cd plank-0.11.89
sed -i 's/if (opacity <= 0.0 || rect.width <= 0 || rect.height <= 0)/if (true || opacity <= 0.0 || rect.width <= 0 || rect.height <= 0)/' lib/Drawing/DockTheme.vala
grep -q 'if (true || opacity' lib/Drawing/DockTheme.vala
DEBFULLNAME="GOS" DEBEMAIL="gos@localhost" dch -v 0.11.89-6+gos1 "GOS: do not draw the active-window glow." -D trixie --force-distribution
DEB_BUILD_OPTIONS=nocheck dpkg-buildpackage -b -uc -us -j4 > "$WORK/build.log" 2>&1
cp ../plank_*gos1*_amd64.deb ../libplank1_*gos1*_amd64.deb ../libplank-common_*gos1*_all.deb "$HERE/"
ls -la "$HERE"/*.deb
