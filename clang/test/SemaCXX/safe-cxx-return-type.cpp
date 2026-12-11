// Under -fsafe-cxx, falling off the end of a non-void function is an error:
// the optimizer treats that path as unreachable.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -Wno-return-type -verify %s
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -D__unsafe= -verify=plain %s

int someReturn(int x) {
  if (x)
    return 1;
} // expected-error {{non-void function does not return a value in all control paths}} plain-warning {{non-void function does not return a value in all control paths}}

int noReturn() {
} // expected-error {{non-void function does not return a value}} plain-warning {{non-void function does not return a value}}

int lambda(int y) {
  auto l = [](int x) -> int {
    if (x)
      return 1;
  }; // expected-error {{non-void lambda does not return a value in all control paths}} plain-warning {{non-void lambda does not return a value in all control paths}}
  return l(y);
}

__unsafe int vouched(int x) {
  if (x)
    return 1;
} // expected-warning {{non-void function does not return a value in all control paths}} plain-warning {{non-void function does not return a value in all control paths}}
