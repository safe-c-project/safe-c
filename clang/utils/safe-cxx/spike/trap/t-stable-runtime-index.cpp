// A run-time index past the end of a table of structs traps.
#include <cstdio>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* ranges() const { return r; }
};
static const R cr[] = {{1, 2}};
const G t[] = {{"a", cr, 1}};
int main(int argc, char**) { std::printf("%d\n", t[argc + 2].n); }
