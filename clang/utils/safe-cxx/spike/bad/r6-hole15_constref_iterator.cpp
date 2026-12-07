// expect: 'r' points into 'vv', which a later call may move or free before 'r' is used
#include <vector>
using It = std::vector<std::vector<int>>::iterator;
void f(const It &it) {
  it->clear();
  it->shrink_to_fit();
}
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  It it = vv.begin();
  int &r = vv[0][0];
  f(it);
  return r;
}
