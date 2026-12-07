// A static const table pointing at another static const table, read by row (a &'static const borrow).
#include <cstdio>
#include <span>
struct R { unsigned short lo = 0, hi = 0; };
struct [[gsl::Pointer]] G {
  const char* name = nullptr;
  const R* r = nullptr;
  int n = 0;
  const R* first() const { return r; }
};
static const R Greek[] = {{880, 883}, {885, 887}};
const G groups[] = {{"Greek", Greek, 2}, {"None", nullptr, 0}};
int main(int argc, char**) {
  const G& g = groups[argc - 1];
  std::printf("%d %d\n", g.n, g.first()->hi);
}
