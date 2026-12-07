// Under Safe C++ the invalidation error names the borrow that dangles, says
// what the call may do, and gives the fix.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -verify %s

namespace std {
template <class T> struct vector {
  T &operator[](unsigned long i);
  void push_back(const T &x);
};
} // namespace std

int f() {
  std::vector<int> v;
  int &r = v[0];  // expected-error {{'r' points into 'v', which a later call may move or free before 'r' is used}}
  v.push_back(2); // expected-note {{this call may move or free what 'v' holds}}
  return r;       // expected-note {{'r' is used here; keep an index instead of a reference, iterator or view, or take it again after the call}}
}

// Adding a view to a container of views taken by reference: the borrows the
// container already holds are only known as "under 'v'", so the error says
// what the function may not do instead of "'v' points into 'v'".
struct [[gsl::Pointer]] Ref {
  Ref(const int &x [[clang::lifetimebound]]);
};
void put(std::vector<Ref> &v, // expected-error {{the borrows 'v' holds are not followed across a call that changes 'v'; a function may not add a view to a container it takes by reference}} expected-error {{a parameter that is a non-const reference to a reference, pointer, view or iterator is not allowed under -fsafe-cxx}}
         const int &x) {
  v.push_back(x); // expected-note {{this call may move or free what 'v' holds}} expected-note {{'v' is used here; return the new view and add it in the caller}}
}
