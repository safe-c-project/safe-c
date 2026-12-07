// expect: 'r' points into 's', which a later call may move or free before 'r' is used
#include <vector>
struct S {
  std::vector<int> a{1}, b{1, 2, 3};
  int &getB() { return b[0]; }
};
void grow(std::vector<int> &v) { v = std::vector<int>(100, 0); }
int main() {
  S s;
  int &r = s.getB();
  grow(s.b);
  r = 1;
  return 0;
}
