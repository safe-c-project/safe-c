// expect: a variable whose type holds a borrow inside a class
#include <vector>
int main() {
  std::vector<bool> vb(8);
  auto r = vb[0];
  vb.resize(100000);
  vb.shrink_to_fit();
  bool b = r;
  return b;
}
