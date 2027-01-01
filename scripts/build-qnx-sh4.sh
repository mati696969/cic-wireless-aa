#!/bin/sh
set -eu
    export PATH="/opt/qnx6-sh4/bin:$PATH"

IMAGE=${QNX_SH4_IMAGE:-ghcr.io/ubis/qnx6-sh4-toolchain:latest}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT=${1:-build-qnx-sh4}
mkdir -p "$ROOT/$OUT"

if ! command -v docker >/dev/null 2>&1; then
  echo "ERROR: Docker CLI not found. Install Docker or run this script on a Docker host." >&2
  exit 127
fi

docker run --rm -u "$(id -u):$(id -g)" \
  -v "$ROOT":/src -w /src "$IMAGE" \
  sh -ec '
    set -eu
    export PATH="/opt/qnx6-sh4/bin:$PATH"
    mkdir -p "$1/obj"
    for src in \
      src/common/usb_identity.c \
      src/rtl8811au/usb_probe.c \
      src/bluetooth/combox_rfcomm.c \
      src/wpp/wpp_frame.c \
      src/wpp/wpp_stream.c \
      src/wpp/aa_transport_state.c \
      src/net/aa_tcp_transport.c \
      src/platform/qnx6/aa_qnx_socket.c; do
      obj="$1/obj/$(echo "$src" | tr "/" "_").o"
      qnx6-sh4-gcc -std=c99 -Wall -Wextra -Wpedantic -Os -m4 \
        -Isrc -Isrc/platform/qnx6 -c "$src" -o "$obj"
    done
    qnx6-sh4-gcc -std=c99 -Wall -Wextra -Wpedantic -Os -m4 \
      src/platform/qnx6/cic_probe.c -o "$1/cic_sh4_probe"
    qnx6-sh4-ar rcs "$1/libcic_wireless_qnx6_sh4.a" "$1"/obj/*.o
    qnx6-sh4-readelf -h "$1/cic_sh4_probe" | grep -q "SuperH"
    echo "Built SH-4 probe: $1/cic_sh4_probe"
    echo "Built SH-4 static archive: $1/libcic_wireless_qnx6_sh4.a"
  ' sh "$OUT"
