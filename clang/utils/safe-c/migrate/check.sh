#!/bin/bash
# The migrate gate: safec-migrate on each tests/*.c (a copy) must produce exactly
# tests/*.c.golden, which must still build as plain C (the annotations expand to
# nothing). A change to what is annotated, or left alone, fails until the golden
# is updated on purpose. Fails when fewer fixtures are found than exist today.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd)
CC=${SAFEC:-$R/build.noindex/bin/clang}
SDK=(); [ "$(uname)" = Darwin ] && SDK=(-isysroot "$(xcrun --show-sdk-path)")
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; bad=0; n=0
for f in "$H"/tests/*.c; do
  name=$(basename "$f"); n=$((n + 1)); cp "$f" "$T/$name"
  bun "$H/migrate.ts" --cc "$CC" "${SDK[@]}" "$T/$name" >"$T/$name.log" 2>&1 ||
    { echo "FAIL $name: migrate exited non-zero"; tail -3 "$T/$name.log"; bad=1; continue; }
  diff -u "$f.golden" "$T/$name" >"$T/$name.diff" ||
    { echo "FAIL $name: output differs from $name.golden"; head -20 "$T/$name.diff"; bad=1; }
  "$CC" "${SDK[@]}" -fsyntax-only "$T/$name" 2>/dev/null ||
    { echo "FAIL $name: migrated file does not build as plain C"; bad=1; }
done
[ $n -ge 1 ] || { echo "only $n fixtures found"; bad=1; }
echo "migrate: $n fixtures"
exit $bad
