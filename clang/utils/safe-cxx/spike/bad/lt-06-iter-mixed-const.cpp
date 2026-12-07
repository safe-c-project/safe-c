// expect: an iterator range whose ends may come from different containers
// Ends of different but convertible types (iterator, const_iterator).
#include <vector>
#include <iterator>
#include <functional>
#include <utility>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
using It = std::vector<int>::iterator;
using CIt = std::vector<int>::const_iterator;
__unsafe static std::vector<int> grab(It b, CIt e) {
  std::vector<int> out;
  std::copy(CIt(b), e, std::back_inserter(out));
  return out;
}
int main() {
  std::vector<int> a(2, 1), c(64, 2);
  return (int)grab(a.begin(), c.cend()).size();
}
