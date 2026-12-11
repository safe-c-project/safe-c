// Blind round 20 fix: a constructor parameter built from a scalar by a
// conversion that copies it (Tag(int)) still lends nothing.
#include <optional>
#include <vector>
struct Tag { int v = 0; Tag(int x) : v(x) {} };
struct Item { Tag t; Item(Tag x) : t(x) {} int get() const { return t.v; } };
int main() {
  std::vector<Item> v;
  std::optional<Item> o;
  { int n = 5; v.emplace_back(n); o.emplace(n); }
  return v[0].get() + o->get() - 10;
}
