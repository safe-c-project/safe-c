#!/bin/bash
# The Safe C and Safe C++ lit tests, one path per line, for the lit gate of check-all.sh.
# A test is found by its name or by a RUN line that passes -fsafe-c or -fsafe-cxx: by name alone,
# clang/test/APINotes/safecxx-*.cpp and two Driver tests were never run by the gate.
# LifetimeSafety and BoundsSafety are left out here: the gate runs those directories whole.
cd "$(dirname "$0")/../../.." || exit 1
list=$({ find clang/test -path '*/Inputs' -prune -o -type f \( -name 'safe-c-*' -o -name 'safe-cxx-*' -o -name 'safecxx-*' -o -name 'safec.*' \) -print
         grep -rlE --exclude-dir=Inputs 'RUN:.*(-fsafe-c|safec\+\+)' clang/test; } |
       grep -v '/LifetimeSafety/\|/BoundsSafety/' | sort -u)
# A search that stops matching would run nothing and pass: expect at least as many tests as exist today.
n=$(printf '%s\n' "$list" | grep -c .)
[ "$n" -lt 244 ] && { echo "only $n Safe C lit tests found, expected 244" >&2; exit 1; }
printf '%s\n' "$list"
