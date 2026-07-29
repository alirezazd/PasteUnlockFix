#!/usr/bin/env bash
# Builds PasteUnlockFix.suprx using the toolchain vendored in toolchain/.
# Nothing is installed system-wide; run setup-toolchain.sh first if toolchain/
# is missing (a fresh clone, or after cleaning it out).
set -euo pipefail

cd "$(dirname "$0")"

export VITASDK="$PWD/toolchain/vitasdk"
export PATH="$VITASDK/bin:$PATH"

if [ ! -x "$VITASDK/bin/arm-vita-eabi-gcc" ]; then
	echo "toolchain missing - run ./setup-toolchain.sh first" >&2
	exit 1
fi

cmake -S . -B build
cmake --build build

echo
echo "built: $PWD/build/PasteUnlockFix.suprx"
