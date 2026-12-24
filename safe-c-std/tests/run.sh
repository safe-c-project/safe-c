#!/bin/bash
# The std gate: each program here builds with Safe C and exits 0 (each checks its
# own results and exits non-zero on a wrong one). Fails when fewer are found than
# exist today, so a glob that stops matching does not pass.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../.." && pwd)
CC=${SAFEC:-$R/build.noindex/bin/clang}
SDK=$( [ "$(uname)" = Darwin ] && echo "-isysroot $(xcrun --show-sdk-path)")
T=$(mktemp -d); bad=0; n=0
for f in "$H"/*.c; do
  name=$(basename "$f" .c); n=$((n + 1))
  "$CC" -fsafe-c $SDK "$f" -o "$T/$name" 2>"$T/$name.err" || { echo "FAIL $name: does not build"; head -3 "$T/$name.err"; bad=1; continue; }
  (cd "$T" && "./$name" >/dev/null 2>&1 </dev/null) || { echo "FAIL $name: exit $?"; bad=1; }
done
[ $n -ge 11 ] || { echo "only $n programs found"; bad=1; }
echo "std: $n programs"
exit $bad
