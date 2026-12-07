// main's argv[i] is trusted as a C string for the whole program, so it may
// only be read, and main may not be called again with other arguments.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -verify %s

void take(const char *);
int main(int argc, char **argv) {
  take(argv[0]);
  argv[0] = argv[1]; // expected-error {{changing or binding a reference to argv[i] is not allowed under -fsafe-cxx}}
  if (argc > 100)
    return main(1, nullptr); // expected-error {{calling main is not allowed under -fsafe-cxx}}
  return 0;
}
