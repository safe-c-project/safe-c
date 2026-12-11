// expect: a thread given something it does not own is not allowed in Safe C++
// The lambda captures n by reference and both threads write it.
#include <safe/join.hpp>
#include <vector>
int main() {
  int n = 0;
  std::vector<int> a, b;
  safe::join([&](std::vector<int> &) { n++; }, a, [&](std::vector<int> &) { n++; }, b);
  return n;
}
