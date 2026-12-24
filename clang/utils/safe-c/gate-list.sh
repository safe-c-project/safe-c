#!/bin/bash
# The gates in check-all.sh and the rows of AGENTS.md's gate table are the same set: a gate with no row is one nobody
# reading the table knows to run, and a row with no gate describes a check that is gone.
cd "$(dirname "$0")/../../.." || exit 1
gates=$(sed -n '/^GATES=(/,/^)/p' clang/utils/safe-c/check-all.sh | sed -n 's/^  "\([a-z0-9]*\)|.*/\1/p' | sort)
rows=$(sed -n '/^| Gate | What it proves/,/^$/p' AGENTS.md | cut -d'|' -f2 | grep -o '`[a-z0-9]*`' | tr -d '`' | sort)
[ "$(echo "$gates" | wc -l)" -ge 37 ] || { echo "only $(echo "$gates" | wc -l) gates read from check-all.sh"; exit 1; }
d=$(diff <(echo "$gates") <(echo "$rows")) || { echo "$d" | sed -n 's/^< /no row in AGENTS.md: /p; s/^> /row for no gate: /p'; exit 1; }
echo "gate list: $(echo "$gates" | wc -l | tr -d ' ') gates, each with a row in AGENTS.md"
