// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
#include <vector>
#include <array>
#include <optional>
#include <span>
#include <deque>
#include <algorithm>
struct [[gsl::Pointer]] VR {
  std::vector<int>& v_;
  VR(std::vector<int>& v) : v_(v) {}
  void push(int x) const { v_.push_back(x); }
};
void all(std::array<VR, 1> vs) { vs[0].push(1); }
int main() { std::vector<int> a(3, 1); a.shrink_to_fit();
  std::array<VR, 1> vs{VR(a)};
  int& r = a[0];
  all(vs);
  return r; }
