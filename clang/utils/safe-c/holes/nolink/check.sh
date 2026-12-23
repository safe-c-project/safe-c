#!/bin/bash
# Multi-file programs whose files disagree about one symbol: 'expect' says
# nolink (each file compiles, and the link fails on a __safec_ marker) or links
# (the files agree, so the program links and exits 0). A file's '//FLAGS:' line
# adds compile flags; a 'link' script links instead. Fails if fewer than 16 ran.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../../.." && pwd)
export CC=${SC:-${SAFEC:-$R/build.noindex/bin/clang}}
export SDKROOT=${SDKROOT:-$(xcrun --show-sdk-path 2>/dev/null)}; [ -n "$SDKROOT" ] || unset SDKROOT
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; ran=0; bad=0
for d in "$H"/*/; do c=$(basename "$d"); want=$(cat "$d/expect")
  mkdir "$T/$c"; cd "$T/$c" || exit 1; ran=$((ran + 1)); ok=1
  for f in "$d"*.c; do
    read -ra X <<< "$(sed -n 's,^//FLAGS:,,p' "$f")"
    "$CC" -fsafe-c -w "${X[@]}" -I "$R/safe-c-std" -c "$f" -o "$(basename "$f" .c).o" 2>err ||
      { echo "$c: $(basename "$f") does not compile: $(grep -m1 error err)"; ok=0; }
  done
  if [ $ok = 1 ]; then
    if [ -f "$d/link" ]; then bash "$d/link" >err 2>&1; else "$CC" *.o -o p >err 2>&1; fi; rc=$?
    case $want in
    nolink) [ $rc != 0 ] && grep -q '__safec_' err || { echo "$c: the link did not fail on a marker"; ok=0; } ;;
    links) [ $rc = 0 ] && ./p >/dev/null 2>err || { echo "$c: does not link and run: $(head -c 300 err)"; ok=0; } ;;
    *) echo "$c: bad expect"; ok=0 ;;
    esac
  fi
  [ $ok = 1 ] || bad=$((bad + 1))
done
echo "nolink: $ran programs, $bad wrong"
[ $ran -ge 16 ] && [ $bad = 0 ]
