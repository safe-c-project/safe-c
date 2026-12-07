// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
// A table holding a reference to a temporary.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
struct [[gsl::Pointer]] Ref { const R& r; };
const Ref t{R{1, 2}};
int main() { std::printf("%d\n", t.r.lo); }
