#!/usr/bin/env bash
# Fetches everything needed to build this plugin into toolchain/, so the build
# depends on nothing installed on the host. Safe to re-run; ~105 MB download.
#
#   toolchain/vitasdk  open-source VitaSDK (arm-vita-eabi gcc + vita-* tools)
#   toolchain/taihen   taiHEN headers and stub libs, copied into the SDK tree
#
# If you keep a packed copy of a finished toolchain/ around, point VITASDK_CACHE
# at the directory holding it and it is unpacked instead of refetched:
#
#   VITASDK_CACHE=/path/to/archives ./setup-toolchain.sh
#
# Repack one with: tar -I 'zstd -10 -T0' -cf "$ARCHIVE_NAME" -C toolchain .
set -euo pipefail

cd "$(dirname "$0")"

VITASDK_URL="https://github.com/vitasdk/autobuilds/releases/download/master-linux-v2.540/vitasdk-x86_64-linux-gnu-2026-05-24_12-05-02.tar.bz2"
TAIHEN_URL="https://github.com/yifanlu/taiHEN/releases/download/v0.11/taihen.tar.gz"
ARCHIVE_NAME="VitaSDK-2.540_with-taiHEN-0.11_linux-x86_64.tar.zst"

if [ -f "toolchain/vitasdk/bin/arm-vita-eabi-gcc" ]; then
	echo "toolchain already present - now run ./build.sh"
	exit 0
fi

mkdir -p toolchain

if [ -n "${VITASDK_CACHE:-}" ] && [ -f "$VITASDK_CACHE/$ARCHIVE_NAME" ]; then
	echo "==> unpacking $ARCHIVE_NAME"
	tar -I zstd -xf "$VITASDK_CACHE/$ARCHIVE_NAME" -C toolchain
	echo "toolchain ready - now run ./build.sh"
	exit 0
fi

cd toolchain

echo "==> downloading VitaSDK"
curl -L "$VITASDK_URL" -o vitasdk.tar.bz2
tar -xjf vitasdk.tar.bz2
rm -f vitasdk.tar.bz2

# taiHEN ships separately from the SDK; its headers and stubs go in the SDK tree
# so that #include <taihen.h> and -ltaihen_stub resolve normally.
echo "==> downloading taiHEN stubs"
mkdir -p taihen/dist
curl -L "$TAIHEN_URL" -o taihen/taihen.tar.gz
tar -xzf taihen/taihen.tar.gz -C taihen/dist
cp taihen/dist/include/taihen.h vitasdk/arm-vita-eabi/include/
cp taihen/dist/lib/*.a vitasdk/arm-vita-eabi/lib/

echo "toolchain ready - now run ./build.sh"
