#!/bin/bash
# For the judge self-test in check.sh: plain clang that accepts anything, standing in for Safe C.
args=(); for a in "$@"; do [ "$a" = -fsafe-c ] || args+=("$a"); done
SDK=$(xcrun --show-sdk-path 2>/dev/null)
exec /usr/bin/clang ${SDK:+-isysroot "$SDK"} -include "$(dirname "$0")/../../../../safe-c-std/safec.h" "${args[@]}"
