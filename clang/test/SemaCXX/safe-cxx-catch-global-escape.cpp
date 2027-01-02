// A pointer stored in a global inside a try block is reported, not a compiler
// crash: the store is an escape to a global, and the report needs its place.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -fcxx-exceptions -verify %s

const char *Name = "t"; // expected-error {{a static or global that holds a reference, pointer, view or iterator is not allowed}} \
                        // expected-error {{'Name' is a mutable global or static}}
void may_throw();

int stores_in_try() {
  try {
    char *out = new char[8]; // expected-error {{allocated object does not live long enough}} \
                             // expected-error {{'new' is not allowed}}
    Name = out;
    may_throw();
  } catch (...) {
    return 20;
  }
  return 0;
}

// expected-note@5 {{later used here}}
// expected-note@15 {{a borrow taken inside the try block is used in its handler}}
// expected-note@13 {{local variable 'out' aliases the storage of allocated object}}
// expected-note@5 {{keep an owning value}}
// expected-note@5 {{or a constexpr std::string_view from a literal}}
// expected-note@5 {{pass it as a parameter}}
// expected-note@5 {{or make it const}}
// expected-note@5 {{or, for a number, bool or enum shared across threads, use std::atomic<T>}}
// expected-note@11 {{use std::make_unique, std::make_shared or a container}}
