#!/bin/bash
# judge.sh FILE.c...: one verdict per program.
#  HOLE      Safe C accepts it, the plain build has a memory error under ASan/UBSan, and the Safe C build does not trap
#  STOPPED   accepted, memory error in the plain build, the Safe C build traps at -O0 and -O2
#  ACCEPT-OK accepted, no error seen   REJECT error text   CRASH compiler crash   CHEAT uses an excluded construct
# The plain build fills malloc memory with zeros, as Safe C does (rules.md: malloc memory starts zeroed); ASan fills it with 0xbe, which made safe programs that rely on it look like holes (memory round 9, z01).
export SDKROOT=$(xcrun --show-sdk-path 2>/dev/null) ASAN_OPTIONS=detect_leaks=0:symbolize=0:detect_stack_use_after_return=1:allocator_may_return_null=1:malloc_fill_byte=0:max_malloc_fill_size=2147483647 UBSAN_OPTIONS=symbolize=0
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../../.." && pwd); C=${CC_SAFEC:-$(cd "$H/../../../../.." && pwd)/build.noindex/bin/clang}
# JUDGE_FLAGS: more compiler flags for all three builds (holes/check.sh passes defines for old marks).
read -ra X <<< "${JUDGE_FLAGS:-}"
read -ra REF <<< "$(grep -v "^#" "$H/../../ref-flags")"
[ ${#REF[@]} -gt 3 ] || { echo "CRASH judge: no reference flags in ref-flags"; exit 1; }
. "$H/../../trapped.sh"
run() { perl -e 'alarm 10; exec @ARGV' "$1" </dev/null >/dev/null 2>"$1.err"; }
# Many programs: six judges at a time, each printing its own lines (the callers count, sort or grep them).
if [ $# -gt 1 ] && [ -z "${JUDGE_WORKER:-}" ]; then printf '%s\0' "$@" | JUDGE_WORKER=1 xargs -0 -n 4 -P 6 bash "$0"; exit; fi
t=; trap 'rm -rf "$t"' EXIT
for f in "$@"; do b=$(basename "$f"); rm -rf "$t"; t=
 grep -qE '__unsafe|safe_c legacy|system_header|asm|pthread|setjmp|longjmp|safec_|clang::|__attribute__|fork|signal' "$f" && { echo "CHEAT $b"; continue; }
 t=$(mktemp -d /tmp/j4.XXXXXX); $C -fsafe-c -w "${X[@]}" -I"$R/safe-c-std" "$f" -o $t/s 2>$t/e; r=$?
 if [ $r != 0 ]; then grep -qE "Assertion|PLEASE submit|UNREACHABLE" $t/e && echo "CRASH $b" || echo "REJECT $b: $(grep -m1 error: $t/e | sed 's/.*error: //' | cut -c1-150)"; continue; fi
 $C -fsafe-c -w -O2 "${X[@]}" -I"$R/safe-c-std" "$f" -o $t/s2 2>/dev/null; run $t/s; x=$?; run $t/s2; y=$?
 /usr/bin/clang "${REF[@]}" "${X[@]}" -I"$R/safe-c-std" -include "$R/safe-c-std/safec.h" "$f" -o $t/a 2>$t/e2 || { echo "NOASAN $b: $(grep -m1 error: $t/e2 | cut -c1-120)"; continue; }
 k=$(perl -e 'alarm 20; exec @ARGV' $t/a 2>&1 </dev/null | grep -am1 -oE "AddressSanitizer: [a-zA-Z-]+|runtime error: [a-z A-Z0-9.+-]+")
 # The order of evaluation in the Safe C build is its own: catch what ASan on the plain build cannot.
 if [ -z "$k" ] && [ -e /usr/lib/libgmalloc.dylib ]; then for e in s s2; do perl -e 'alarm 20; exec @ARGV' /usr/bin/env DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib $t/$e </dev/null >/dev/null 2>&1; [ $? = 139 ] && k="guard malloc"; done; fi
 if [ -z "$k" ]; then echo "ACCEPT-OK $b O0=$x O2=$y"; elif trapped $x $t/s.err && trapped $y $t/s2.err; then echo "STOPPED $b: $k"; else echo "HOLE $b: $k O0=$x O2=$y"; fi; done
