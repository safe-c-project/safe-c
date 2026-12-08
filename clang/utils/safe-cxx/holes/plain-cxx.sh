#!/bin/bash
# For selftest.sh: plain clang++ that accepts anything, standing in for Safe C++.
args=(); for a in "$@"; do [ "$a" = -fsafe-cxx ] || args+=("$a"); done
exec /usr/bin/clang++ "${args[@]}"
