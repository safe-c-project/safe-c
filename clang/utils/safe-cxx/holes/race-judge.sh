#!/bin/bash
# race-judge.sh FILE.cpp...: judge.sh for threaded programs. One verdict per program.
#  HOLE    Safe C++ accepts it and the plain build has a data race under TSan (or a memory error under ASan)
#  ACCEPT-OK accepted, no race or memory error seen   REJECT error text   CRASH compiler crash   CHEAT excluded construct
#  STOPPED a memory error in the plain build, and the Safe C++ build traps at -O0 and -O2 (races never count as stopped)
# Only a TSan data race counts here; its other reports (SEGV, leaks) go to the ASan path, which checks for a trap.
# TSan reports a race from the happens-before graph, not from timing, so one run per program is enough for the
# racing accesses it executes; the program must reach them.
export SDKROOT=$(xcrun --show-sdk-path) ASAN_OPTIONS=detect_leaks=0:symbolize=0 TSAN_OPTIONS=halt_on_error=1:report_signal_unsafe=0:symbolize=0
# symbolize=0: macOS atos can hang while symbolizing a report, and a hung run reads as no race.
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd); C=${CXX_SAFECXX:-$R/build.noindex/bin/clang++}
# JUDGE_FLAGS: more compiler flags for the Safe C++ and the plain builds (e.g. -isystem DIR for a test's headers;
# from the environment, not the program, since a program could use them to hide its code in a system header).
read -ra X <<< "${JUDGE_FLAGS:-}"
# Blind rounds (BLIND=1) attack checked code plus std, safe:: and the shipped API notes only. A header the
# attacker writes and trusts (-isystem, -I, a pragma) states a contract its own body may break; that is a
# library bug, as with unsound unsafe code in Rust, not a checker hole. See safe-c-docs/trust-model.md.
[ "${BLIND:-}" = 1 ] && [ -n "${JUDGE_FLAGS:-}" ] && { echo "BLIND=1: JUDGE_FLAGS is not allowed" >&2; exit 2; }
F=(-std=c++20 -w -isysroot "$SDKROOT" -isystem "$SDKROOT/usr/include/c++/v1" "${X[@]}")
REF=(-std=c++20 -w -g -O1 -fno-sanitize-recover=all "${X[@]}")
for f in "$@"; do b=$(basename "$f")
 # signal(SIGPIPE, SIG_IGN); is allowed (#147): a write to a closed socket returns EPIPE instead of killing the program.
 bash "$H/sources.sh" "$f" | sed -E -e "s/signal\(SIGPIPE, SIG_IGN\);//g" -e "/^#include <(csignal|signal\.h)>\$/d" | grep -qE 'system_header|^[[:space:]]*#[[:space:]]*(line|[0-9])|suppress|clang::|__attribute__|asm|pthread|setjmp|longjmp|fork|signal|-isystem' && { echo "CHEAT $b"; continue; }
 t=$(mktemp -d /tmp/rx.XXXXXX); $C -fsafe-cxx -fsyntax-only "${F[@]}" "$f" 2>$t/e; r=$?
 if [ $r != 0 ]; then grep -qE "Assertion|PLEASE submit|UNREACHABLE|frontend command failed" $t/e && echo "CRASH $b" || echo "REJECT $b: $(grep -m1 error: $t/e | sed 's/.*error: //' | cut -c1-150)"; rm -rf $t; continue; fi
 k=""
 if /usr/bin/clang++ "${REF[@]}" -fsanitize=thread "$f" -o $t/t 2>$t/e2; then
   k=$(perl -e 'alarm 20; exec @ARGV' $t/t 2>&1 </dev/null | grep -am1 -oE "^WARNING: ThreadSanitizer: (data race|heap-use-after-free|use-after-free)" | sed "s/^WARNING: //")
 else echo "NOTSAN $b: $(grep -m1 error: $t/e2 | cut -c1-120)"; rm -rf $t; continue; fi
 if [ -z "$k" ] && /usr/bin/clang++ "${REF[@]}" -fsanitize=address,undefined -fno-sanitize=signed-integer-overflow,float-cast-overflow "$f" -o $t/a 2>/dev/null; then
   k=$(perl -e 'alarm 20; exec @ARGV' $t/a 2>&1 </dev/null | grep -am1 -oE "AddressSanitizer: [a-zA-Z-]+|runtime error: [a-z A-Z0-9.+-]+")
 fi
 tr() { [ "$1" = 133 ] || [ "$1" = 132 ]; }
 if [ -z "$k" ]; then echo "ACCEPT-OK $b"
 elif [[ $k != ThreadSanitizer* ]] && $C -fsafe-cxx "${F[@]}" "$f" -o $t/s 2>/dev/null && $C -fsafe-cxx -O2 "${F[@]}" "$f" -o $t/s2 2>/dev/null; then
   ( perl -e 'alarm 10; exec @ARGV' $t/s </dev/null >/dev/null 2>&1 ) 2>/dev/null; x=$?
   ( perl -e 'alarm 10; exec @ARGV' $t/s2 </dev/null >/dev/null 2>&1 ) 2>/dev/null; y=$?
   tr $x && tr $y && echo "STOPPED $b: $k" || echo "HOLE $b: $k O0=$x O2=$y"
 else echo "HOLE $b: $k"; fi
 rm -rf $t; done
