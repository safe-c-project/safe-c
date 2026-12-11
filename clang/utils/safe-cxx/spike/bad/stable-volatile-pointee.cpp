// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
// A table pointing at volatile data.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
static const volatile R vr[] = {{1, 2}};
struct [[gsl::Pointer]] V { const volatile R* r = nullptr; };
const V t = {vr};
int main() { std::printf("%d\n", t.r->lo); }
