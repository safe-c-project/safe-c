#!/bin/bash
# Replays of CVE-class bugs from the Magma benchmark (v1.2), each the vulnerable logic written in Safe C by hand (README.md).
#  all.txt: the first 20 of the 80 patches of libpng, libtiff, libsndfile, lua, sqlite3 and libxml2, by sha1 of the patch's path.
#           The bad input must be rejected at compile time or trap (exit 133 or 132, see ../trapped.sh). (XML003, TIF014, SQL012 are not memory bugs.)
#  uaf.txt: every bug whose CVE is called a use after free (4). The bad version must be rejected at compile time.
# In both, the fixed version (-DGOOD) must compile and exit 0.
#  nginx/: ten nginx CVEs of 2026 (nginx/README.md); nginx/expect.txt says what each bug-safe.c does, and each fix-safe.c must
#          compile and exit 0.
#  magma.txt: the rest of Magma's C bugs with a CVE number; what each must do is in magma-expect.txt.
# Fails if any program fails, or if a count is not the expected one.
H=$(cd "$(dirname "$0")" && pwd); C=${SAFEC:-$H/../../../../build.noindex/bin/clang}; export SDKROOT=$(xcrun --show-sdk-path 2>/dev/null)
T=$(mktemp -d /tmp/cve.XXXXXX); bad=0; n=0
mkdir $T/all $T/uaf
awk -v d=$T/all 'BEGIN{h="#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n#ifdef GOOD\n#define V(a, b) (b)\n#else\n#define V(a, b) (a)\n#endif\n"} /^\/\/\/\//{f=d"/"$2".c"; printf "%s",h > f; next}{print > f}' "$H/all.txt"
awk -v d=$T/uaf 'BEGIN{h="#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#ifdef GOOD\n#undef GOOD\n#define GOOD 1\n#else\n#define GOOD 0\n#endif\n"} /^\/\/\/\//{f=d"/"$2".c"; printf "%s",h > f; next}{print > f}' "$H/uaf.txt"
. "$H/../trapped.sh"
good() { # file: the fixed version compiles and exits 0
  $C -fsafe-c -w -O2 -DGOOD "$1" -o $T/g 2>/dev/null && $T/g >/dev/null 2>&1
}
for f in $T/all/*.c $T/uaf/*.c; do
  [ -f "$f" ] || continue
  n=$((n + 1)); id=$(basename $f .c); kind=$(basename $(dirname $f))
  if ! $C -fsafe-c -w -O2 $f -o $T/b 2>$T/e; then v="REJECTED $id: $(grep -m1 error: $T/e | sed 's/.*error: //' | cut -c1-90)"
  elif [ $kind = uaf ]; then v="MISSED   $id: accepted"; bad=1
  else $T/b >/dev/null 2>$T/b.err; x=$?; trapped $x $T/b.err && v="STOPPED  $id" || { v="MISSED   $id: bad input exit $x"; bad=1; }; fi
  if good $f; then echo "$v (good input runs)"; else echo "$v; FIXED VERSION FAILS"; bad=1; fi
done
echo "$n programs"
[ $n = 23 ] || { echo "expected 23 programs (18 in all.txt, 5 in uaf.txt)"; bad=1; }
# nginx/: ten nginx CVEs of 2026, one directory each; nginx/expect.txt says what each bug-safe.c must do.
m=0
while read -r id verdict text; do
  case "$id" in ''|'#'*) continue ;; esac
  m=$((m + 1)); d=$H/nginx/$id; got=accepted
  if ! $C -fsafe-c -w -O2 $d/bug-safe.c -o $T/nb 2>$T/ne; then got=rejected
  else $T/nb >$T/no 2>$T/nerr; x=$?
    if trapped $x $T/nerr; then got=stopped
    elif [ $x = 0 ] && awk '/^\$document_root:/ { n++; for (i = 2; i <= NF; i++) { if (z && $i != "00") bad = 1; if ($i == "00") z = 1 } } END { exit !(n && z && !bad) }' $T/no; then got=zeroed
    elif [ $x = 0 ]; then got=missed; fi
  fi
  ok=0; [ "$got" = "$verdict" ] && ok=1
  [ $ok = 1 ] && [ "$verdict" = rejected ] && ! grep error: $T/ne | grep -qF -- "$text" && ok=0
  if [ $ok = 1 ]; then v="$(echo $verdict | tr a-z A-Z) nginx $id"; else v="CHANGED  nginx $id: expected $verdict, got $got$(grep -m1 error: $T/ne | sed 's/.*error: /: /' | cut -c1-90)"; bad=1; fi
  if $C -fsafe-c -w -O2 $d/fix-safe.c -o $T/nf 2>/dev/null && $T/nf >/dev/null 2>&1; then echo "$v (fixed version runs)"; else echo "$v; FIXED VERSION FAILS"; bad=1; fi
done < $H/nginx/expect.txt
echo "$m nginx programs"
[ $m = 10 ] || { echo "expected 10 nginx programs"; bad=1; }
# magma.txt: every other bug with a CVE number in Magma's C libraries. magma-expect.txt says what the bad version of each does
# (which code refuses it, or which function stops it) and, where the library's own fix is refused too, by which code.
# Each case is also built as plain C (plain.h) with ASan and UBSan: the bad version must be reported and the fixed one must not.
export ASAN_OPTIONS=symbolize=0  # the symbolizer hangs on some Macs
PLAIN=${PLAIN_CC:-/usr/bin/clang}; k=0; rejected=0; stopped=0; reported=0
lim() { perl -e 'alarm 20; exec @ARGV' "$@"; }  # not timeout(1), which can hide that a child died of a signal
code() { grep -m1 error: "$1" | grep -oE 'SC[0-9]{4}' | tail -1; }
flagged() { grep -qE 'runtime error:|ERROR: AddressSanitizer' "$1"; }
mkdir $T/magma
awk -v d=$T/magma 'BEGIN{h="#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n#include <limits.h>\n#include <math.h>\n#ifdef PLAIN\n#include \"plain.h\"\n#endif\n#ifdef GOOD\n#undef GOOD\n#define GOOD 1\n#else\n#define GOOD 0\n#endif\n#ifndef UPSTREAM\n#define UPSTREAM 0\n#endif\n"} /^\/\/\/\//{f=d"/"$2".c"; printf "%s",h > f; next}{print > f}' "$H/magma.txt"
while read -r id verdict where upstream; do
  case "$id" in ''|'#'*) continue ;; esac
  k=$((k + 1)); f=$T/magma/$id.c; got="missed"
  [ -f $f ] || { echo "CHANGED  $id: not in magma.txt"; bad=1; continue; }
  if ! lim $C -fsafe-c -w -O2 $f -o $T/mb 2>$T/me; then got="rejected $(code $T/me)"
  else lim $T/mb >/dev/null 2>$T/merr; x=$?
    if trapped $x $T/merr; then got="stopped $(sed -n "s/^panicked in '\([^']*\)'.*/\1/p" $T/merr | head -1)"; else got="missed (exit $x)"; fi
  fi
  v="$(echo $verdict | tr a-z A-Z) $id: $where"; wrong=
  if [ "$got" != "$verdict $where" ]; then v="CHANGED  $id: expected $verdict $where, got $got"; wrong=1
  elif [ $verdict = rejected ]; then rejected=$((rejected + 1)); else stopped=$((stopped + 1)); fi
  { lim $C -fsafe-c -w -O2 -DGOOD $f -o $T/mg 2>/dev/null && lim $T/mg >/dev/null 2>&1; } || { v="$v; FIXED VERSION FAILS"; wrong=1; }
  if [ -n "$upstream" ]; then
    if lim $C -fsafe-c -w -O2 -DGOOD -DUPSTREAM=1 $f -o $T/mu 2>$T/me; then u=accepted; else u=$(code $T/me); fi
    v="$v (library's own fix: $u)"; [ "$u" = "$upstream" ] || { v="$v, EXPECTED $upstream"; wrong=1; }
  fi
  if [ -x "$PLAIN" ]; then
    if lim $PLAIN -w -DPLAIN -I"$H" -fsanitize=address,undefined $f -o $T/pb && lim $PLAIN -w -DPLAIN -DGOOD -I"$H" -fsanitize=address,undefined $f -o $T/pg; then
      lim $T/pb >/dev/null 2>$T/pberr
      if flagged $T/pberr; then reported=$((reported + 1)); else v="$v; SANITIZERS DON'T REPORT THE BUG"; wrong=1; fi
      lim $T/pg >/dev/null 2>$T/pgerr && ! flagged $T/pgerr || { v="$v; FIXED VERSION FAILS AS PLAIN C"; wrong=1; }
    else v="$v; DOES NOT BUILD AS PLAIN C"; wrong=1; fi
  fi
  echo "$v"; [ -z "$wrong" ] || bad=1
done < "$H/magma-expect.txt"
if [ -x "$PLAIN" ]; then ref="$reported reported by ASan or UBSan"; else ref="SANITIZER REFERENCE NOT RUN, no $PLAIN (set PLAIN_CC)"; bad=1; fi
echo "$k magma programs: $rejected rejected, $stopped stopped, $ref"
[ $k = 75 ] && [ $(ls $T/magma | wc -l) = 75 ] || { echo "expected 75 magma programs in magma.txt and magma-expect.txt"; bad=1; }
rm -rf $T/magma $T/mb $T/mg $T/mu $T/pb $T/pg
exit $bad
