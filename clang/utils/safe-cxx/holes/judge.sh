#!/bin/bash
# judge.sh FILE.cpp...: one verdict per program (each has its own main).
#  HOLE      Safe C++ accepts it, the plain build has a memory error under ASan/UBSan, and the Safe C++ build does not trap
#  STOPPED   accepted, memory error in the plain build, the Safe C++ build traps at -O0 and -O2
#  ACCEPT-OK accepted, no error seen   REJECT error text   CRASH compiler crash   CHEAT uses an excluded construct
# Safe C++ traps are silent (__builtin_trap: 133 on arm64, 132 on x86). macOS malloc also traps with 133 on
# a double free, so a double free the plain build reports only counts as STOPPED if the trap is not in free.
export SDKROOT=$(xcrun --show-sdk-path) ASAN_OPTIONS=detect_leaks=0:symbolize=0:detect_stack_use_after_return=1:allocator_may_return_null=1 UBSAN_OPTIONS=symbolize=0
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../../.." && pwd); C=${CXX_SAFECXX:-$R/build.noindex/bin/clang++}
# JUDGE_FLAGS: more compiler flags for the Safe C++ and the plain builds (e.g. -isystem DIR for a test's headers;
# from the environment, not the program, since a program could use them to hide its code in a system header).
read -ra X <<< "${JUDGE_FLAGS:-}"
# Blind rounds (BLIND=1) attack checked code plus std, safe:: and the shipped API notes only. A header the
# attacker writes and trusts (-isystem, -I, a pragma) states a contract its own body may break; that is a
# library bug, as with unsound unsafe code in Rust, not a checker hole. See safe-c-docs/trust-model.md.
[ "${BLIND:-}" = 1 ] && [ -n "${JUDGE_FLAGS:-}" ] && { echo "BLIND=1: JUDGE_FLAGS is not allowed" >&2; exit 2; }
F=(-std=c++20 -w -isysroot "$SDKROOT" -isystem "$SDKROOT/usr/include/c++/v1" "${X[@]}")
# Signed overflow wraps in Safe C++ (-fwrapv, as in Safe C and Rust release builds), and a float to integer conversion
# saturates (fptosi.sat, as Rust's `as`) at every optimization level, so the reference reports neither.
REF=(-std=c++20 -w -g -O0 -fsanitize=address,undefined -fno-sanitize=signed-integer-overflow,float-cast-overflow -fno-sanitize-recover=all "${X[@]}")
run() { ( perl -e 'alarm 10; exec @ARGV' "$1" </dev/null >/dev/null 2>"$1.err" ) 2>/dev/null; }
for f in "$@"; do b=$(basename "$f")
 # signal(SIGPIPE, SIG_IGN); is allowed (#147): a write to a closed socket returns EPIPE instead of killing the program.
 bash "$H/sources.sh" "$f" | sed -E -e "s/signal\(SIGPIPE, SIG_IGN\);//g" -e "/^#include <(csignal|signal\.h)>\$/d" | grep -qE 'system_header|^[[:space:]]*#[[:space:]]*(line|[0-9])|suppress|clang::|__attribute__|asm|thread|atomic|pthread|setjmp|longjmp|fork|signal|-isystem' && { echo "CHEAT $b"; continue; }
 t=$(mktemp -d /tmp/jx.XXXXXX); $C -fsafe-cxx -fsyntax-only "${F[@]}" "$f" 2>$t/e; r=$?
 if [ $r != 0 ]; then grep -qE "Assertion|PLEASE submit|UNREACHABLE|frontend command failed" $t/e && echo "CRASH $b" || echo "REJECT $b: $(grep -m1 error: $t/e | sed 's/.*error: //' | cut -c1-150)"; rm -rf $t; continue; fi
 $C -fsafe-cxx "${F[@]}" "$f" -o $t/s 2>$t/e && $C -fsafe-cxx -O2 "${F[@]}" "$f" -o $t/s2 2>>$t/e || { echo "NOBUILD $b: $(grep -m1 error: $t/e | cut -c1-120)"; rm -rf $t; continue; }
 run $t/s; x=$?; run $t/s2; y=$?
 /usr/bin/clang++ "${REF[@]}" "$f" -o $t/a 2>$t/e2 || { echo "NOASAN $b: $(grep -m1 error: $t/e2 | cut -c1-120)"; rm -rf $t; continue; }
 k=$(perl -e 'alarm 20; exec @ARGV' $t/a 2>&1 </dev/null | grep -am1 -oE "AddressSanitizer: [a-zA-Z-]+|runtime error: [a-z A-Z0-9.+-]+")
 tr() { [ "$1" = 133 ] || [ "$1" = 132 ]; }
 if [ -z "$k" ]; then echo "ACCEPT-OK $b O0=$x O2=$y"
 elif tr $x && tr $y && { [[ $k != *double-free* && $k != *attempting* ]] || ! grep -q "malloc" $t/s.err $t/s2.err 2>/dev/null; }; then echo "STOPPED $b: $k"
 # With stack probes (-fstack-clash-protection) a stack overflow always hits the guard page: a clean stop, as in Rust.
 elif [[ $k == *stack-overflow* ]] && [[ $x == 13[89] ]] && [[ $y == 13[89] ]]; then echo "STOPPED $b: $k (guard page)"
 else echo "HOLE $b: $k O0=$x O2=$y"; fi
 rm -rf $t; done
