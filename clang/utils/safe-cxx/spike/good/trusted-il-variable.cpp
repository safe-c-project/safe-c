// An initializer_list variable keeps its backing array to the end of its scope, so a trusted view built from it
// in that scope is fine; so is a range-for over a braced list.
#include <cstddef>
#include <cstdio>
#include <initializer_list>
class __unsafe IL {
  const int* p_ = nullptr; std::size_t n_ = 0;
public:
  __unsafe IL(std::initializer_list<int> l) : p_(l.begin()), n_(l.size()) {}
  __unsafe int at(std::size_t i) const { return i < n_ ? p_[i] : -1; }
};
int sum(std::initializer_list<int> l) { int t = 0; for (int x : l) t += x; return t; }
int main(int argc, char**) {
  auto il = {argc, argc, argc};
  IL f(il);
  std::initializer_list<int> copy = il;
  IL g(copy);
  int t = 0;
  for (int x : {argc, 2}) t += x;
  printf("%d %d %d %d\n", f.at(1), g.at(0), t, sum({1, 2}));
}
