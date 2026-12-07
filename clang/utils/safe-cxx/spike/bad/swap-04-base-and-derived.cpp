// expect: a swap, iter_swap or iter_move of our own
// A swap of a base and a derived object: one derived object binds both.
#include <vector>
struct Base {
  std::vector<int> v;
};
struct Derived : Base {};
void swap(Base& a, Derived& b) {
  for (int x : a.v)
    b.v.push_back(x);
}
Derived& same(Derived& d) { return d; }
int main() {
  Derived d;
  d.v = {1, 2, 3};
  swap(d, same(d));
  return (int)d.v.size();
}
