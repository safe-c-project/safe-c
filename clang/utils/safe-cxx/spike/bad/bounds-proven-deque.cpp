// expect: it does not follow the size of a 'std::deque'
#include <cstddef>
#include <deque>
// __bounds_proven promised a proof, and this got a run-time check without a word.
[[clang::annotate("safec_bounds_proven")]] int get(const std::deque<int> &d, std::size_t i) {
  if (i >= d.size())
    return 0;
  return d[i];
}
int main() { return get(std::deque<int>(4), 1); }
