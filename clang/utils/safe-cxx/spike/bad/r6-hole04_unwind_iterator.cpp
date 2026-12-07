// expect: local variable 'w' does not live long enough
#include <vector>
int main() {
  std::vector<int> v(4, 1);
  auto it = v.begin();
  try {
    std::vector<int> w(4, 2);
    it = w.begin();
    throw 1;
  } catch (int) {
    return *it;
  }
  return 0;
}
