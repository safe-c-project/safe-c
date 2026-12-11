// expect: a swap, iter_swap or iter_move of our own
// swap_ranges(v, v) makes the library call our swap with one element as both
// arguments. The body is fine for two objects; for one, the loop pushes into
// the vector it is reading.
#include <algorithm>
#include <vector>
struct Buf {
  std::vector<int> v;
};
void swap(Buf& a, Buf& b) {
  for (int x : a.v)
    b.v.push_back(x);
}
int main() {
  std::vector<Buf> bufs(1, Buf{{1, 2, 3}});
  std::ranges::swap_ranges(bufs, bufs);
  return (int)bufs[0].v.size();
}
