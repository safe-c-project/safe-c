#!/bin/bash
# Multi-file Safe C++ programs. Every .cpp in a directory is compiled with
# -fsafe-cxx and linked. ok-* programs must link and exit 0. Every other one
# (two files that disagree about a symbol's type, lifetime contract, class
# layout or inline body; blind round 18) must fail to link on a
# __safecxx_defined_without_safe_cxx_or_differently marker or trap at startup.
# Fails if a case is wrong or fewer than 14 ran.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd)
C=${CXX:-$R/build.noindex/bin/clang++}; S=$(xcrun --show-sdk-path 2>/dev/null)
F=(-fsafe-cxx -std=c++20 -w ${S:+-isysroot "$S"})
n=0; bad=0
for d in "$H"/*/; do
  name=$(basename "$d"); t=$(mktemp -d); n=$((n+1)); ok=1
  for f in "$d"*.cpp; do
    "$C" "${F[@]}" -O1 -c "$f" -o "$t/$(basename "$f").o" 2>"$t/e" || { ok=0; break; }
  done
  if [ $ok = 0 ]; then verdict="does not compile: $(grep -m1 error: "$t/e" | cut -c1-100)"
  elif ! "$C" ${S:+-isysroot "$S"} "$t"/*.o -o "$t/a" 2>"$t/l"; then
    # Every undefined symbol must be a marker: a symbol nobody defines also leaves its marker undefined,
    # and that is a broken test program, not a caught mismatch.
    M=__safecxx_defined_without_safe_cxx_or_differently
    grep -q $M "$t/l" && ! grep -E '^  "|undefined (symbol|reference)' "$t/l" | grep -qv $M &&
      verdict=linkfail || verdict="link error: $(grep -E '^  "|undefined (symbol|reference)' "$t/l" | grep -v $M | head -1)"
  else
    "$t/a" >/dev/null 2>&1; rc=$?
    case $rc in 0) verdict=ran ;; 132|133) verdict=trapped ;; *) verdict="exit $rc" ;; esac
  fi
  case "$name:$verdict" in
    ok-*:ran) ;;
    ok-*:*) bad=$((bad+1)); echo "FAIL $name: $verdict" ;;
    *:linkfail|*:trapped) ;;
    *) bad=$((bad+1)); echo "FAIL $name: $verdict" ;;
  esac
  rm -rf "$t"
done
[ $n -lt 14 ] && { bad=$((bad+1)); echo "FAIL only $n programs found, expected 14"; }
echo "safe-cxx link: $n programs, $bad wrong"
[ $bad = 0 ]
