#!/usr/bin/env bash
# Build inside the official devkitPro image. Usage: scripts/docker-build.sh [make args]
set -euo pipefail
cd "$(dirname "$0")/.."
exec docker run --rm -v "$PWD":/project -w /project devkitpro/devkitppc:latest make "$@"
