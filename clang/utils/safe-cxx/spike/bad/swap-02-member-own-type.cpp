// expect: a swap, iter_swap or iter_move of our own
// A member swap taking its own class can be called with the object itself.
#include <vector>
struct Buf {
  std::vector<int> v;
  void swap(Buf& o) {
    for (int x : v)
      o.v.push_back(x);
  }
};
Buf& same(Buf& b) { return b; }
int main() {
  Buf b{{1, 2, 3}};
  b.swap(same(b));
  return (int)b.v.size();
}
