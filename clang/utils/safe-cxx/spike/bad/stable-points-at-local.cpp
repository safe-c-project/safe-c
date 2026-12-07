// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
// A static table pointing at a local array, which is gone after the call.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
const R* f() { const R loc[] = {{1, 2}}; static const G t[] = {{"a", loc, 1}}; return t[0].ranges(); }
int main() { std::printf("%d\n", f()->lo); }
