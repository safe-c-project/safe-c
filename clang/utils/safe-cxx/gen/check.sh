#!/bin/bash
# check.sh FILE.cpp...: one line each: PASS (Safe C++ accepts), REJECT (Safe C++ error), CRASH (compiler crash),
# INVALID (not valid plain C++).
# Safe mode runs first. When its first error is a Safe C++ diagnostic the program must already have been valid
# C++ (the safety checks only run on code that type-checks), so the plain compile is skipped. Any other error
# is confirmed with a plain compile to separate INVALID from REJECT.
export SDKROOT=${SDKROOT:-$(xcrun --show-sdk-path)}
C=${CXX_SAFECXX:?}
F=(-std=c++20 -w -isysroot "$SDKROOT" -isystem "$SDKROOT/usr/include/c++/v1" -fsyntax-only)
CRASHRE="PLEASE submit|frontend command failed|Assertion|UNREACHABLE"
t=$(mktemp -d /tmp/gc.XXXXXX)
for f in "$@"; do b=$(basename "$f")
  if "$C" -fsafe-cxx "${F[@]}" "$f" 2>"$t/e"; then echo "PASS $b"; continue; fi
  if grep -qE "$CRASHRE" "$t/e"; then echo "CRASH $b"; continue; fi
  first=$(grep -m1 'error:' "$t/e")
  if ! grep -qE 'Safe C\+\+|-fsafe-cxx|lifetime-safety' <<<"$first"; then
    if ! "$C" "${F[@]}" "$f" 2>"$t/p"; then
      grep -qE "$CRASHRE" "$t/p" && echo "CRASH $b: plain build" || echo "INVALID $b"
      continue
    fi
  fi
  echo "REJECT $b: $(sed 's/.*error: //' <<<"$first" | cut -c1-150)"
done
rm -rf "$t"
