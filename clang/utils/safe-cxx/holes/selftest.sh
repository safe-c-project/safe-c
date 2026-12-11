#!/bin/bash
# Gate audit for judge.sh and race-judge.sh: with plain clang++ standing in for Safe C++, each must call
# a known bug a HOLE. A judge whose oracle stops matching (TSan hung symbolizing, a UBSan message it
# cannot parse) reports ACCEPT-OK for everything and would never fail again.
H=$(cd "$(dirname "$0")" && pwd); fail=0
expect() { case "$2" in "$1"*) echo "ok   $2" ;; *) echo "FAIL want $1, got: $2"; fail=1 ;; esac; }
expect HOLE "$(CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/race-judge.sh" "$H/selftest/race.cpp")"
expect HOLE "$(CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/judge.sh" "$H/selftest/shift.cpp")"
# The ASan oracle of each judge (race-judge.sh falls back to it when TSan saw no race).
expect HOLE "$(CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/judge.sh" "$H/selftest/uaf.cpp")"
expect HOLE "$(CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/race-judge.sh" "$H/selftest/uaf.cpp")"
expect ACCEPT-OK "$(CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/judge.sh" "$H/selftest/sigpipe.cpp")"
t=$(mktemp -d); sed 's/SIGPIPE, SIG_IGN/SIGSEGV, SIG_IGN/' "$H/selftest/sigpipe.cpp" >"$t/sigsegv.cpp"
expect CHEAT "$(bash "$H/judge.sh" "$t/sigsegv.cpp")"
# JUDGE_FLAGS reaches both builds: without it the header is not found.
mkdir "$t/inc" && echo 'inline int seven() { return 7; }' >"$t/inc/seven.h"
printf '#include <seven.h>\nint main() { return seven() - 7; }\n' >"$t/inc-use.cpp"
expect ACCEPT-OK "$(JUDGE_FLAGS="-isystem $t/inc" CXX_SAFECXX="$H/plain-cxx.sh" bash "$H/judge.sh" "$t/inc-use.cpp")"
# A trusted header the attacker writes is CHEAT, whether it is a quoted include with the pragma or a line marker.
expect CHEAT "$(bash "$H/judge.sh" "$H/selftest/hidden.cpp")"
expect CHEAT "$(bash "$H/race-judge.sh" "$H/selftest/hidden.cpp")"
expect CHEAT "$(bash "$H/judge.sh" "$H/selftest/linemarker.cpp")"
# BLIND=1 refuses extra include directories.
BLIND=1 JUDGE_FLAGS="-isystem $t/inc" bash "$H/judge.sh" "$t/inc-use.cpp" 2>/dev/null; [ $? = 2 ] && echo "ok   BLIND refuses JUDGE_FLAGS" || { echo "FAIL BLIND accepted JUDGE_FLAGS"; fail=1; }
rm -rf "$t"; exit $fail
