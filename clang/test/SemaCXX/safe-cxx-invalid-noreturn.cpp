// Under -fsafe-cxx, a [[noreturn]] function that can return is an error: the
// caller's code after the call was compiled as unreachable.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -fcxx-exceptions -Wno-invalid-noreturn -verify %s
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fcxx-exceptions -verify=plain %s

[[noreturn]] void fail(bool c) {
  if (c)
    throw 1;
} // expected-error {{function declared 'noreturn' should not return}} plain-warning {{function declared 'noreturn' should not return}}

[[noreturn]] void loops() {
  for (;;) {
  }
}
