// expect: a call that may change memory a borrow still in use points into
#include <vector>
#include <functional>
#include <string>
struct [[gsl::Pointer]] VR {
  std::vector<int>& v_;
  VR(std::vector<int>& v) : v_(v) {}
  void push(int x) { v_.push_back(x); }
  void cpush(int x) const { v_.push_back(x); }
  void operator()(int x) const { v_.push_back(x); }
  int go() const { auto it = v_.begin(); cpush(1); return *it; }
};
int main() { std::vector<int> a(3, 1); a.shrink_to_fit(); VR x(a); return x.go(); }
