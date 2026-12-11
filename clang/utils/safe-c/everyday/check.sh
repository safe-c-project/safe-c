#!/bin/bash
# The everyday gate: each after/ program (an ordinary program changed the smallest way that Safe C accepts, see README.md)
# still builds with -fsafe-c and exits 0. Nothing ran these before, and one stopped building unnoticed when the
# function-level __unsafe lint landed. Fails when fewer programs are found than exist today.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd)
CC=${SAFEC:-$R/build.noindex/bin/clang}
SDK=$( [ "$(uname)" = Darwin ] && echo "-isysroot $(xcrun --show-sdk-path)")
T=$(mktemp -d); bad=0; n=0
for f in "$H"/after/*.c; do
  name=$(basename "$f" .c); n=$((n + 1))
  "$CC" -fsafe-c $SDK "$f" -o "$T/$name" 2>"$T/$name.err" || { echo "FAIL $name: does not build"; grep -m2 error: "$T/$name.err"; bad=1; continue; }
  (cd "$T" && "./$name" >/dev/null 2>&1 </dev/null) || { echo "FAIL $name: exit $?"; bad=1; }
done
[ $n -ge 17 ] || { echo "only $n programs found"; bad=1; }
echo "everyday: $n programs"
exit $bad
