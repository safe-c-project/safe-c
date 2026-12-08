**What this changes, and why:**

**Gates run** (paste the lines from `clang/utils/safe-c/check-all.sh`):

```
```

**If it rejects more code:** the new lit test, run on the compiler before this change (it must fail there):

**If it accepts more code:** which kind it is, a bug fix or a library entry ([Requests](../safe-c-docs/trust-model.md#requests)); a new rule or new trusted code needs a maintainer's OK in the issue first. Then why it is sound (Lean proof, or the argument), the tests for the unsafe forms next to it, and the `corpus` output.

- [ ] No expected test output changed in the same commit as the checker, or each change is explained above
- [ ] `corpus/verdicts.txt` and `corpus/accepted.txt` not edited by hand
