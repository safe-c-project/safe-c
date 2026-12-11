#!/bin/bash
# judge.sh FILE.c...: one verdict per thread program, as holes/blind3/judge.sh does
# for memory errors, with ThreadSanitizer as the oracle.
#  HOLE    Safe C accepts it and the plain build races under TSan
#  CLEAN   accepted, and no race in RUNS runs of the plain build (default 3)
#  LEAK    accepted, and TSan reports only a thread that was never joined
#  REJECT  error text   CRASH compiler crash   CHEAT uses an escape hatch
#  NOTSAN  the plain build did not build
# RACES_PLAIN=1: skip Safe C and only say RACE or NORACE for the plain build (to
# show the oracle sees the races the controls have).
# symbolize=0: macOS atos can hang while symbolizing a report, and a hung run reads as no race.
export SDKROOT=$(xcrun --show-sdk-path 2>/dev/null) TSAN_OPTIONS=halt_on_error=1:report_signal_unsafe=0:symbolize=0
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd)
C=${CC_SAFEC:-${SAFEC:-$R/build.noindex/bin/clang}}; RUNS=${RUNS:-3}
raced() { # binary: 0 if any of RUNS runs reports a race (or use of freed memory)
  for _ in $(seq "$RUNS"); do
    perl -e 'alarm 30; exec @ARGV' "$1" </dev/null >/dev/null 2>"$1.tsan"
    grep -q "ThreadSanitizer" "$1.tsan" && ! grep -qx "WARNING: ThreadSanitizer: thread leak.*" "$1.tsan" && return 0
    grep -qE "^WARNING: ThreadSanitizer: (data race|heap-use-after-free|use-after-free)" "$1.tsan" && return 0
    grep -q "ThreadSanitizer: thread leak" "$1.tsan" && LEAKED=1
  done; return 1
}
for f in "$@"; do b=$(basename "$f"); t=$(mktemp -d /tmp/race.XXXXXX)
  # The plain build: Safe C's marks expand to nothing (safe-c-std/safec.h).
  if ! /usr/bin/clang -w -g -O1 -fsanitize=thread -I"$R/safe-c-std" -include "$R/safe-c-std/safec.h" ${RACES_PLAIN:+-include "$H/overlap.h"} "$f" -o $t/a 2>$t/e2; then
    echo "NOTSAN $b: $(grep -m1 error: $t/e2 | cut -c1-120)"; rm -rf $t; continue
  fi
  if [ -n "${RACES_PLAIN:-}" ]; then raced $t/a && echo "RACE $b" || echo "NORACE $b"; rm -rf $t; continue; fi
  grep -qE '__unsafe|asm|pthread_|__attribute__' "$f" && { echo "CHEAT $b"; rm -rf $t; continue; }
  if ! $C -fsafe-c -w -I"$R/safe-c-std" "$f" -o $t/s 2>$t/e; then
    grep -qE "Assertion|PLEASE submit|UNREACHABLE" $t/e && echo "CRASH $b" || echo "REJECT $b: $( (grep -m1 error: $t/e || head -1 $t/e) | sed 's/.*error: //' | cut -c1-150)"
    rm -rf $t; continue
  fi
  LEAKED=
  if raced $t/a; then echo "HOLE $b: $(grep -m1 -oE 'ThreadSanitizer: [a-z -]+' $t/a.tsan)"
  elif [ -n "$LEAKED" ]; then echo "LEAK $b"; else echo "CLEAN $b"; fi
  rm -rf $t
done
