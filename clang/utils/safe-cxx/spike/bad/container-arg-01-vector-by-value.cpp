// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
#include <vector>
struct [[gsl::Pointer]] VR {
  std::vector<int>& v_;
  VR(std::vector<int>& v) : v_(v) {}
  void push(int x) { v_.push_back(x); }
};
void all(std::vector<VR> vs) { VR x = vs[0]; x.push(1); }
int main() {
  std::vector<int> a(3, 1);
  a.shrink_to_fit();
  std::vector<VR> vs;
  vs.push_back(VR(a));
  int& r = a[0];
  all(vs);   // reallocates a
  return r;
}
