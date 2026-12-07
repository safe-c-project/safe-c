// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <iterator>
#include <vector>
void f(std::vector<int> &w) {
  std::copy(w.begin(), w.end(), std::back_inserter(w));
}
