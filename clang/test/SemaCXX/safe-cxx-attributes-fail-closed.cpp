// Safe C++ refuses an attribute it has no rule for, as Safe C does: an
// attribute can change what the optimizer assumes or how a function is called,
// and a new one from upstream Clang must not be accepted by default.
// RUN: %clang_cc1 -triple arm64-apple-macos14 -std=c++20 -fsafe-cxx -fsyntax-only -verify %s
struct [[clang::trivial_abi]] Moved { int x = 0; }; // expected-error {{'trivial_abi' is not implemented in}}
__attribute__((optnone)) int slow(int n) { return n; }
__attribute__((returns_twice)) int twice(); // expected-error {{'returns_twice' is not implemented in}}
__attribute__((disable_sanitizer_instrumentation)) int bare(int n); // expected-error {{'disable_sanitizer_instrumentation' is not implemented in}}
__attribute__((nothrow)) int quiet(int n);
int undef(__attribute__((maybe_undef)) int n); // expected-error {{'maybe_undef' is not implemented in}}

// Listed: standard attributes and Safe C++'s own annotations.
[[nodiscard]] int result();
[[noreturn]] void stop();
struct Empty {};
struct Holder { [[no_unique_address]] Empty e; int x = 0; };

// Neither of these may crash the compiler: a refused attribute's handler does
// not run, and 'lifetimes' takes names.
__attribute__((swift_async_error(1))) int async_error(int n); // expected-error {{'swift_async_error' is not implemented in}}
__attribute__((lifetimes(1, 2))) int numbers(int n);          // expected-error {{'lifetimes' attribute requires parameter 1 to be an identifier}}
