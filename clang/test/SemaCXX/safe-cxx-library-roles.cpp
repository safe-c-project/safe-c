// Safe C++ reads a library call by the standard's signature, not by one
// library's parameter or class names: a library spelled unlike libc++ gets
// the same errors.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %S/Inputs -verify %s

#include <safe-cxx-mock-library.h>

void f(std::vector<int> &v, std::vector<int> &w) {
  // expected-error@+3 {{an argument that overlaps a mutable reference argument}}
  // expected-error@+2 {{an algorithm writing through a plain output iterator}}
  // expected-error@+1 {{an iterator range that is not X.begin(), X.end() is not allowed under -fsafe-cxx}}
  std::copy(v.begin(), w.end(), w.begin());
  std::copy(v.begin(), v.end(), w.begin()); // expected-error {{an algorithm writing through a plain output iterator is not allowed under -fsafe-cxx}}
  // expected-error@+1 {{an iterator range whose ends may come from different containers}}
  std::equal(v.begin(), v.end(), w.begin()); // expected-error {{an algorithm that reads a second range given only by its start is not allowed under -fsafe-cxx}}
  auto it = v.begin();
  std::ranges::advance(it, w.begin()); // expected-error {{passing a reference, view or iterator variable to be changed is not allowed under -fsafe-cxx}}
}
