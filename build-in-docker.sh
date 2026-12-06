#!/bin/bash
# Build GOS inside a Debian 13 container (works on any Linux or macOS host with Docker).
set -euo pipefail
cd "$(dirname "$0")"
docker run --rm --privileged \
    -v "$PWD":/gos \
    -e COVE_URL="${COVE_URL:-}" \
    debian:trixie \
    bash -c "apt-get update && apt-get install -y live-build sudo curl && /gos/build.sh"
