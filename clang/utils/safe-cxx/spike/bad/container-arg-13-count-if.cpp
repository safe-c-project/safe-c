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

int main() { std::vector<int> a(3, 1); a.shrink_to_fit();
  std::vector<VR> vs; vs.push_back(VR(a));
  int& r = a[0];
  (void)std::count_if(vs.begin(), vs.end(), [](const VR& x) { x.push(1); return true; });
  return r; }
