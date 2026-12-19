#!/usr/bin/env bash
# Builds OpenRGB with the sample controller added, in Docker, to show that it compiles and
# links there and that the program still starts. Nothing is installed on this machine, and
# the container has no access to any device.
#   openrgb-sample/test/build-in-openrgb.sh <path to an OpenRGB checkout>
# Takes several minutes: it's a full OpenRGB build. Needs Docker.
set -euo pipefail

[[ $# -eq 1 && -f "$1/OpenRGB.pro" ]] || { echo "usage: $0 <path to an OpenRGB checkout>" >&2; exit 2; }
openrgb="$(cd "$1" && pwd)"
sample="$(cd "$(dirname "$0")/.." && pwd)"
work="$(mktemp -d)"

cat > "$work/Dockerfile" <<'DOCKERFILE'
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential pkg-config git ca-certificates \
    qt6-base-dev qt6-base-dev-tools qt6-tools-dev-tools qmake6 \
    libusb-1.0-0-dev libhidapi-dev libmbedtls-dev \
 && rm -rf /var/lib/apt/lists/*
COPY . /src
COPY --from=sample . /src/Controllers/GigabyteAorusMonitorController
WORKDIR /src
RUN qmake6 OpenRGB.pro > /dev/null && make -j"$(nproc)" > /tmp/make.log 2>&1 \
 || { grep -E "error|Error" /tmp/make.log | head -40; exit 1; }
DOCKERFILE

docker build -q -f "$work/Dockerfile" \
  --build-context "sample=$sample/Controllers/GigabyteAorusMonitorController" \
  -t openrgb-with-aorus-monitor-sample "$openrgb"

docker run --rm openrgb-with-aorus-monitor-sample sh -c '
  warnings="$(grep -E "warning|error" /tmp/make.log | grep -c AorusMonitor)"
  echo "compiler warnings or errors naming the sample: $warnings"
  strings /src/openrgb | grep -q "Gigabyte AORUS Monitor" && echo "the detector is in the binary"
  QT_QPA_PLATFORM=offscreen timeout 60 /src/openrgb --noautoconnect --list-devices > /tmp/run.log 2>&1
  echo "openrgb --list-devices exit: $?"
  [ "$warnings" = 0 ]'
