// expect: an iterator range that is not X.begin(), X.end()
// A range made of two iterators the checker cannot tie to one whole
// container stays refused now that adjacent_find is listed (#178).
#include <algorithm>
#include <vector>

bool partial_range_rejected(const std::vector<int> &v) {
  if (v.size() < 2)
    return false;
  return std::adjacent_find(v.begin(), v.begin() + 1) != v.end();
}

int main() { return partial_range_rejected(std::vector<int>{1, 1}) ? 1 : 0; }
