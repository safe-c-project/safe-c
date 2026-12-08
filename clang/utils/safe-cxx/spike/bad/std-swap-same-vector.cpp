// Two mutable references into one vector stay refused; use std::iter_swap
// (issue #146).
// expect: an argument that overlaps a mutable reference argument
#include <utility>
#include <vector>
void f(std::vector<int> &v) {
  if (v.size() >= 2)
    std::swap(v[0], v[1]);
}
