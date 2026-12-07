// expect: a static or global that holds a reference, pointer, view or iterator
// A table that is not const can be reassigned to point anywhere.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
static const R cr[] = {{1, 2}};
G t[] = {{"a", cr, 1}};
int main() { t[0] = G{}; std::printf("%d\n", t[0].ranges()->lo); }
