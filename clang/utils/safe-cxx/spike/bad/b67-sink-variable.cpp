// expect: a variable holding std::back_inserter, std::inserter or a stream iterator
#include <algorithm>
#include <iterator>
#include <vector>
void f(std::vector<int> &v, const std::vector<int> &w) {
  auto bi = std::back_inserter(v);
  std::copy(w.begin(), w.end(), bi);
}
