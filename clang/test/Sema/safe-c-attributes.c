// RUN: %clang_cc1 -fsyntax-only -std=c23 -fsafe-c -fbounds-safety -verify -verify-ignore-unexpected=note %s

#include <ptrcheck.h>

// SafeCAttrs.def decides about every attribute, wherever it is written.

// Supported: they don't promise anything about memory.
__attribute__((optnone)) int o(int n) { return n; }
__attribute__((zero_call_used_regs("used"))) int z(int n) { return n; }
__attribute__((not_tail_called)) int t(int n) { return n; }
__attribute__((disable_tail_calls)) int t2(int n) { return t(n); }
__attribute__((nouwtable)) int u(int n) { return n; }
__attribute__((speculative_load_hardening)) int s(int n) { return n; }
__attribute__((nocommon)) int global;

// C23's [[noreturn]] is checked like _Noreturn.
[[noreturn]] void stop(void) { for (;;) {} }
[[noreturn]] void returns(void) { } // expected-error {{should not return}}

// Not implemented, with the reason.
__attribute__((swiftasynccall)) void a(void); // expected-error {{'swiftasynccall' is not implemented in Safe C: every declaration of the function, and every pointer to it, has to agree on how it is called; remove it}}
__attribute__((preserve_most)) void p(void);  // expected-error {{'preserve_most' is not implemented in Safe C}}
__attribute__((returns_twice)) int r(void);   // expected-error {{'returns_twice' is not implemented in Safe C: it is a promise that nothing checks}}
__attribute__((nonblocking)) void nb(void);   // expected-error {{'nonblocking' is not implemented in Safe C: it belongs to another check}}

// For another language.
__attribute__((trivial_abi)) int c(int n);    // expected-error {{'trivial_abi' is an attribute for C++, not for Safe C}}
__attribute__((iboutlet)) extern int *q;      // expected-error {{'iboutlet' is an attribute for Objective-C}}

// A type attribute where Clang would drop it without a word.
struct __attribute__((address_space(1))) S { int x; }; // expected-error {{'address_space' is not implemented in Safe C}}

// Loop hints only steer the optimizer, except this one: it is told that no
// iteration reads what an earlier one wrote.
void loops(int n, int *__counted_by(n) d, const int *__counted_by(n) from) {
#pragma clang loop vectorize(enable) interleave_count(2)
  for (int i = 0; i < n; i++)
    d[i] = from[i];
#pragma clang loop vectorize(assume_safety) // expected-error {{'assume_safety' can switch off Safe C's checks}}
  for (int i = 1; i < n; i++)
    d[i] = from[i - 1];
#pragma clang loop interleave(assume_safety) // expected-error {{'assume_safety' can switch off Safe C's checks}}
  for (int i = 1; i < n; i++)
    d[i] = from[i - 1];
}

// A label has no type to attach a count to (this crashed).
void label(int n) {
l: __attribute__((counted_by(n))); // expected-error {{attribute only applies to variables, functions and struct members}}
  if (n)
    goto l;
}

// Two that contradict each other.
int tail(int n) { [[clang::musttail]] return t(n); } // expected-error {{cannot perform a tail call to function 't'}}
