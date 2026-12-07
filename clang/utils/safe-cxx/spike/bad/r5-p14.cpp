// expect: catching by non-const reference
#include <vector>
int main() {
  int r = 0;
  try {
    throw std::vector<int>(10, 1);
  } catch (std::vector<int> &s) {
    try {
      throw;
    } catch (std::vector<int> &t) {
      t.assign(1000, s[0]);
      r = t[999];
    }
  }
  return r;
}
