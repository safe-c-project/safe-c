#!/bin/bash
# Programs that once got past the compiler (a/b/c.txt: the Lean out-argument
# work, 2026-11-24; sections "//// name", pre.h prepended) and dfree.c, void/,
# frees/ and the other folders of single programs, and the multi-file programs in link/. Each is judged by
# blind3/judge.sh, the same judge as the attacks: a HOLE, CRASH or NOASAN verdict fails, and so does judging
# fewer programs than exist today.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd)
export CC_SAFEC=${SC:-${SAFEC:-$R/build.noindex/bin/clang}}
export SDKROOT=${SDKROOT:-$(xcrun --show-sdk-path 2>/dev/null)}; [ -n "$SDKROOT" ] || unset SDKROOT
T=$(mktemp -d); cd "$T" || exit 1
# The judges only see a memory error ASan reports; check the reference flags still report one. (symbolize=0: macOS atos can hang after the report, as the judges already avoid.)
read -ra REF <<< "$(grep -v '^#' "$H/../ref-flags")"
for o in -O0 -O1; do
  /usr/bin/clang "${REF[@]}" $o "$H/ref-selftest.c" -o ref 2>/dev/null && ASAN_OPTIONS=symbolize=0 ./ref 2>&1 | grep -q "ERROR: AddressSanitizer: [a-z-]*-buffer-overflow" ||
    { echo "ref-flags at $o: no ASan report on ref-selftest.c"; exit 1; }
done
# And the judge: a double free that Safe C did not stop must be a HOLE, not STOPPED.
cp "$H/judge-selftest.c" .
v=$(CC_SAFEC="$H/plain-cc.sh" bash "$H/blind3/judge.sh" judge-selftest.c 2>/dev/null </dev/null)
case "$v" in HOLE*) ;; *) echo "judge self-test: a double free was judged '$v', not HOLE"; exit 1;; esac
rm judge-selftest.c
# The prelude every a/b/c program starts with compiles on its own: when it did not
# (it used a pointer-to-pointer parameter the language dropped), every one of
# those programs was rejected by it and none could find a hole.
printf '#include "pre.h"\nint main(void) { return 0; }\n' > pre-only.c
"$CC_SAFEC" -fsafe-c ${SDKROOT:+-isysroot "$SDKROOT"} -fsyntax-only -D_Exclusive= -D_View= -D_Unchecked= -I "$H" pre-only.c >pre.err 2>&1 ||
  { echo "pre.h does not compile under Safe C:"; grep error pre.err | head -3; exit 1; }
rm pre-only.c pre.err
for x in a b c; do
  awk -v pre="$H/pre.h" '/^\/\/\/\//{f=$2".c"; while((getline l < pre)>0) print l > f; close(pre); next}{print > f}' "$H/$x.txt"
done
cp "$H/dfree.c" .
# Named by folder, so that two folders' f10.c are two programs.
for d in void frees juliet tags round6 round7 round8 round9 round10 round11 round12 audit fields apple; do
  for f in "$H/$d"/*.c; do cp "$f" "$d-$(basename "$f")" || exit 1; done
done
# Marks some of these programs use that Safe C no longer has.
export JUDGE_FLAGS='-D_Taken_if_true= -D_Taken_if_zero= -D_Exclusive= -D_View= -D_Unchecked= -D_Returns_owned= -D_Lifetimebound= -D_Unsynchronized= -D_Takes(N)= -D_Drop(f)=__attribute__((cleanup(f)))'
out=$(bash "$H/blind3/judge.sh" *.c 2>/dev/null </dev/null)
echo "$out" | grep -E "^(HOLE|CRASH|NOASAN|CHEAT)"
total=$(echo "$out" | grep -c .); holes=$(echo "$out" | grep -cE "^(HOLE|CRASH|NOASAN|CHEAT)")
# The second blind attack's programs (blind2/p): its 'CHEAT's use an escape
# hatch on purpose, so only a HOLE, CRASH or NOASAN fails. (Its last hole, an
# atomic_store through a _Nullable pointer, was closed 2026-11-29.)
mkdir b2 && cp "$H"/blind2/p/*.c b2/ && cd b2 || exit 1
out2=$(JUDGE_FLAGS= bash "$H/blind3/judge.sh" *.c 2>/dev/null </dev/null); cd ..
echo "$out2" | grep -E "^(HOLE|CRASH|NOASAN)" | sed 's/^/blind2: /'
total2=$(echo "$out2" | grep -c .); holes2=$(echo "$out2" | grep -cE "^(HOLE|CRASH|NOASAN)")
# Multi-file programs: a struct one file sees only declared (link/check.sh).
link=$(bash "$H/link/check.sh" 2>&1); linkrc=$?
echo "$link" | grep -v '^link:'
# Each round13 program must be refused with the code its "// expect:" line names, or a rule could stop working
# behind another one. Some do harm the judge cannot see (a file made with a garbage mode, a race).
must=0; nmust=0
for f in "$H"/round13/*.c; do
  "$CC_SAFEC" -fsafe-c -w ${SDKROOT:+-isysroot "$SDKROOT"} -I "$R/safe-c-std" -c "$f" -o must.o >must.err 2>&1 &&
    { echo "round13: $(basename "$f") is accepted"; must=1; }
  grep -q 'fatal error' must.err && { echo "round13: $(basename "$f"): $(grep -m1 'fatal error' must.err)"; must=1; }
  want=$(sed -n 's|^// expect: ||p' "$f"); nmust=$((nmust + 1))
  [ -n "$want" ] && grep -q "error: .*\[$want\]$" must.err ||
    { echo "round13: $(basename "$f"): expected ${want:-an expect line}, got $(grep -m1 -oE '\[SC[0-9]+\]$' must.err)"; must=1; }
done
# Files that disagree about a symbol must not link (nolink/check.sh).
nolink=$(bash "$H/nolink/check.sh" 2>&1); nolinkrc=$?
echo "$nolink" | grep -v '^nolink:'
# Programs the judge cannot rule on (it calls __unsafe a CHEAT, and it ignores a program
# that traps with no memory error): each runs/*-traps.c must trap at -O0 and -O2, every
# other runs/*.c must exit 0 at both.
. "$H/../trapped.sh"; nruns=0; badruns=0; sdk=$(xcrun --show-sdk-path 2>/dev/null)
for f in "$H"/runs/*.c; do b=$(basename "$f" .c)
  for o in -O0 -O2; do nruns=$((nruns + 1))
    "$CC_SAFEC" -fsafe-c -w $o ${sdk:+-isysroot "$sdk"} "$f" -o "runs-$b" 2>/dev/null ||
      { echo "runs: $b $o does not build"; badruns=$((badruns + 1)); continue; }
    perl -e 'alarm 10; exec @ARGV' "./runs-$b" </dev/null >/dev/null 2>"runs-$b.err"; x=$?
    case $b in
      *-traps) trapped $x "runs-$b.err" || { echo "runs: $b $o did not trap (exit $x)"; badruns=$((badruns + 1)); } ;;
      *) [ $x = 0 ] || { echo "runs: $b $o exit $x"; badruns=$((badruns + 1)); } ;;
    esac
  done
done
echo "$total programs, $holes holes; blind2: $total2 programs, $holes2 holes; $(echo "$link" | tail -1); $(echo "$nolink" | tail -1); runs: $nruns runs, $badruns wrong"
[ "$total" -ge 244 ] && [ "$holes" -eq 0 ] && [ "$total2" -ge 105 ] && [ "$holes2" -eq 0 ] && [ $linkrc = 0 ] && [ $nolinkrc = 0 ] && [ $must = 0 ] && [ $nmust -ge 16 ] &&
  [ "$nruns" -ge 16 ] && [ "$badruns" -eq 0 ]
