#!/bin/bash
# Every Safe C gate, against one built compiler, with one line per gate. Exits non-zero if any gate fails.
#   clang/utils/safe-c/check-all.sh            all gates
#   clang/utils/safe-c/check-all.sh lit docs   only the gates named
#   clang/utils/safe-c/check-all.sh --ci       what the release build runs: all but the gates in NOT_IN_CI
# SAFEC=path/to/clang picks the compiler (default build.noindex/bin/clang); the lit gate uses that build's llvm-lit.
R=$(cd "$(dirname "$0")/../../.." && pwd); cd "$R" || exit 1
export SAFEC=${SAFEC:-$R/build.noindex/bin/clang}; export SDKROOT=${SDKROOT:-$(xcrun --show-sdk-path 2>/dev/null)}
B=$(dirname "$(dirname "$SAFEC")")
LOG=$(mktemp -d); fails=0

# name | command. Each command's last line of output is shown; its exit status decides pass or fail.
GATES=(
  # Every Safe C / Safe C++ test at any depth (CIR/CodeGen, SemaCXX, Headers, APINotes too), by name or by
  # the flag on its RUN line; lit-tests.sh fails when it finds fewer than exist today.
  "lit|T=\$(bash clang/utils/safe-c/lit-tests.sh) && $B/bin/llvm-lit -s \$T clang/test/Sema/LifetimeSafety clang/test/BoundsSafety"
  "headers|cmp clang/lib/Headers/safec.h safe-c-std/safec.h && echo 'safec.h: both copies identical' && bun clang/utils/safe-c/libc/apinotes-sync.ts"
  "libc|bash clang/utils/safe-c/libc/check.sh"
  # The C library functions whose result must be used (MustUseResult in the notes) are the ones glibc annotates,
  # read from its pinned headers, plus the short list in must-use.ts; both notes files carry them.
  "mustuse|bun clang/utils/safe-c/libc/must-use.ts --clang $B/bin/clang"
  "misuse|bash safe-c-std/misuse/check.sh"
  "docs|bun clang/utils/safe-c/gen-readme.ts --check && bun clang/utils/safe-c/docs-check.ts && bun clang/utils/safe-c/prose-check.ts"
  # Every Safe C error code (SafeCErrors.def) has a program in errors/ that the compiler refuses with it.
  "cerrors|bun clang/utils/safe-c/gen-error-pages.ts --check"
  # Every entry of the C standard's list of undefined behavior has the answer that undefined-behavior.md gives.
  "undefined|bun clang/utils/safe-c/undefined/check.ts"
  "corpus|bun clang/utils/safe-c/corpus/check.ts"
  # Builds the corpus: a crash after the checks pass is invisible to -fsyntax-only.
  "crash|bun clang/utils/safe-c/crash-check.ts --cc=$B/bin/clang"
  # The tool that shows every program two compilers treat differently still sees a difference (a few programs, seconds;
  # run it with --old=<clang> over all of them before landing a cleanup).
  "fingerprint|bun clang/utils/safe-c/fingerprint.ts --selftest --only=clang/test/Frontend/safe-c-own"
  # The same programs against glibc's headers, which say nothing about sizes (issues 5 to 7).
  # The corpus against libcs whose headers say nothing about sizes, by Ubuntu's packages (libc-headers.sh).
  "glibc|bun clang/utils/safe-c/corpus/check.ts --libc=glibc"
  "musl|bun clang/utils/safe-c/corpus/check.ts --libc=musl"
  "picolibc|bun clang/utils/safe-c/corpus/check.ts --libc=picolibc"
  # On Linux, natively: what glibc accepts and macOS rejects, and every accepted program, run under ASan.
  "linux|bun clang/utils/safe-c/corpus/check.ts --linux --audit"
  "holes|bash clang/utils/safe-c/holes/check.sh"
  # The programs of the first blind attack, several with two files or a ThreadSanitizer oracle.
  "blind|bun clang/utils/safe-c/holes/blind/run.ts"
  # 200 random programs on fixed seeds (fuzz.sh fails on a hole, and when nearly nothing compiles: the
  # generator rotted unnoticed once, when the language changed and no gate ran it).
  "fuzz|FUZZ_OUT=\$(mktemp -d) bash clang/utils/safe-c/fuzz/fuzz.sh 1000 200 gate"
  # Random integer casts, sums and guards in __bounds_proven functions, run on boundary values.
  "intfuzz|bun clang/utils/safe-c/fuzz/int.ts $B/bin/clang 1 20000"
  "cve|bash clang/utils/safe-c/cve/run.sh"
  "ports|bash safe-c-notes/ports/test-ports.sh"
  "types|bash safe-c-types/check.sh"
  "races|bash clang/utils/safe-c/races/check.sh"
  "std|bash safe-c-std/tests/run.sh"
  "everyday|bash clang/utils/safe-c/everyday/check.sh"
  # Programs from a port of the Linux kernel: what was fixed stays fixed, and code beside it stays refused.
  "kernel|bun clang/utils/safe-c/kernel/check.ts"
  "migrate|bash clang/utils/safe-c/migrate/check.sh"
  "lean|bash safe-c-lean/check.sh"
  # Safe C++: every bad/ program rejected, good/ compiles, trap/ builds and traps; then the member matrix (no hole,
  # no wrong lifetime error on a std member beyond known-wrong-errors.txt).
  "cxx|CXX=$B/bin/clang++ bash clang/utils/safe-cxx/spike/run.sh && SAFECXX=$B/bin/clang++ bun clang/utils/safe-cxx/matrix/matrix.ts --check"
  # Safe C++ respellings: each bad/ program rewritten into equivalent spellings (s.operator[](i), a class
  # derived from the std type, a same-type cast, ...) must stay refused; fails on any HOLE or compiler crash.
  # The default sample (400 programs per transform, about 8,000 mutants) takes about 17 minutes on 10 cores.
  "respell|bun clang/utils/safe-cxx/respell/respell.ts --check --cxx $B/bin/clang++"
  # Safe C++ across files: disagreeing declarations fail to link or stop at startup.
  "cxxlink|CXX=$B/bin/clang++ bash clang/utils/safe-cxx/link/check.sh"
  # Every Stmt/Expr kind in StmtNodes.td has one row in SafeCXXKinds.def, every Refused kind C++ can reach has a
  # census test that shows it refused, and every function a row cites exists (clang/utils/safe-cxx/kinds).
  "kinds|bun clang/utils/safe-cxx/kinds/check.ts"
  # Every attribute spelling in Attr.td, on each kind of declaration: the ones Safe C++ accepts are exactly
  # clang/utils/safe-cxx/attrs/accepted.txt, and none crashes the compiler.
  "attrs|bun clang/utils/safe-cxx/attrs/check.ts --clang $B/bin/clang"
  # Every builtin in Builtins.td, called with each argument form and compiled to an object for two targets: the
  # ones checked C and C++ can call are clang/utils/safe-c/builtins/accepted-*.txt, and none crashes the compiler.
  "builtins|bun clang/utils/safe-c/builtins/check.ts --clang $B/bin/clang"
  "cxxconform|CXX=$B/bin/clang++ bun clang/utils/safe-cxx/conformance/gen.ts --check"
  # A borrow taken through a user function or a library member, a change below it, then a use: nothing a user
  # function returns is accepted (the proved rule), and nothing accepted through the library table fails under ASan.
  # One program in five; drop --every for all 48,000 (hours).
  "cxxdepth|CXX=$B/bin/clang++ bun clang/utils/safe-cxx/resultdepth/gen.ts --check --every 5 --jobs 2"
  # 111 real, fixed memory bugs from open source C++ projects, each as a bad program ASan reports and a fixed twin:
  # every bad one is refused or stopped at run time, and the verdicts match expected.tsv (clang/utils/safe-cxx/replay).
  "cxxreplay|CXX_SAFECXX=$B/bin/clang++ bun clang/utils/safe-cxx/replay/run.ts"
  # The Safe C++ hole judges still call a known race and a known UBSan error a HOLE (plain clang++ as the checker).
  # __bounds_proven under Safe C++: no libc++ bounds trap left at -O2 in a proven function, and the count still
  # sees the trap in an unproven one (clang/utils/safe-cxx/bounds-proven).
  "cxxbounds|CXX=$B/bin/clang++ bash clang/utils/safe-cxx/bounds-proven/measure.sh"
  "cxxjudge|bash clang/utils/safe-cxx/holes/selftest.sh"
  "asmtable|bun clang/utils/safe-c/check-asm-table.ts $B/bin/llvm-tblgen"
  # Every gate here has a row in AGENTS.md's table, and the table has no other.
  "gatelist|bash clang/utils/safe-c/gate-list.sh"
  # The 19 adversarial cases of the C++ Profiles report P4415R0: each gives the first error recorded in
  # expected.txt, or compiles where it says accepted (A17, valid C++; see the folder's README).
  "p4415|CXX=$B/bin/clang++ bash clang/utils/safe-cxx/p4415/run.sh"
  # The SafeCXXEffect notes (reads, keeps-elements) against libc++ at run time: a reference taken before
  # the call must name the same live element after it, under ASan (Homebrew clang++, the SDK's libc++); for reads an
  # iterator must too, and libc++ must declare the member const. Then coverage: no std member the spike programs
  # and ports call is missing a note it needs (Safe C++ takes such a member at its worst).
  "effects|SAFECXX=$B/bin/clang++ bun clang/utils/safe-cxx/effect-check/check.ts"
)

# Gates 'check-all.sh --ci' leaves out, each with its reason. A gate missing here runs in CI, so a new one is never
# forgotten: the list used to be written out in safe-c.yml, and nine gates were not on it.
NOT_IN_CI=(
  "lean|has a job of its own"
  "linux|runs on the Linux builds"
  "cxxconform|over an hour; run it before a release"
  "cxxdepth|about half an hour and needs ASan runs; run it before a release"
  "cxxreplay|needs ASan runs; run it before a release"
  "respell|about 17 minutes on 10 cores, over an hour on a runner; run it before a release"
  "effects|needs Homebrew's LLVM, which the runner does not have; run it before a release"
)
if [ "$1" = --ci ]; then
  shift; [ $# = 0 ] || { echo "--ci takes no gate names"; exit 2; }
  for x in "${NOT_IN_CI[@]}"; do
    known=0; for g in "${GATES[@]}"; do [ "${g%%|*}" = "${x%%|*}" ] && known=1; done
    [ $known = 1 ] || { echo "NOT_IN_CI names no gate: ${x%%|*}"; exit 2; }
    printf '%-8s not in CI: %s\n' "${x%%|*}" "${x#*|}"
  done
  for g in "${GATES[@]}"; do
    skip=0; for x in "${NOT_IN_CI[@]}"; do [ "${g%%|*}" = "${x%%|*}" ] && skip=1; done
    [ $skip = 0 ] && set -- "$@" "${g%%|*}"
  done
fi
want=" $* "
# A misspelled gate name would run nothing and exit 0.
for w in "$@"; do
  known=0; for g in "${GATES[@]}"; do [ "${g%%|*}" = "$w" ] && known=1; done
  [ $known = 1 ] || { echo "no gate named '$w'"; exit 2; }
done
# The gates that run on Linux so far (the others call xcrun, libgmalloc or the macOS SDK).
LINUX_GATES="linux"
printf '%-8s %-6s %6s  %s\n' gate result secs "last line"
for g in "${GATES[@]}"; do
  name=${g%%|*}; cmd=${g#*|}
  [ $# -gt 0 ] && [[ "$want" != *" $name "* ]] && continue
  # With no names: the gates for this platform. The others are listed, so a skipped gate is never silent.
  if [ $# = 0 ] && { { [ "$(uname)" = Darwin ] && [ "$name" = linux ]; } || { [ "$(uname)" != Darwin ] && [[ " $LINUX_GATES " != *" $name "* ]]; }; }; then
    printf '%-8s %-6s %6s  %s\n' "$name" skip - "not on $(uname)"; continue
  fi
  t0=$(date +%s)
  bash -c "$cmd" >"$LOG/$name" 2>&1; rc=$?
  t=$(( $(date +%s) - t0 ))
  [ $rc = 0 ] && res=pass || { res=FAIL; fails=$((fails + 1)); [ -n "$CI" ] && cat "$LOG/$name"; }
  printf '%-8s %-6s %6s  %s\n' "$name" "$res" "$t" "$(grep -v '^\s*$' "$LOG/$name" | tail -1 | cut -c1-110)"
done
[ $fails -gt 0 ] && echo "$fails gate(s) failed; full output in $LOG"
exit $((fails > 0))
