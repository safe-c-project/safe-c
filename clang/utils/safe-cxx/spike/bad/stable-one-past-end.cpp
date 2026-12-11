// expect: pointer arithmetic
// A table entry pointing one past the end of its array.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
static const R cr[] = {{1, 2}};
const G t[] = {{"a", cr + 1, 0}};
int main() { std::printf("%d\n", t[0].ranges()->lo); }
