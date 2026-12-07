// expect: catching by non-const reference
#include <vector>
int main() {
  int r = 0;
  try {
    throw std::vector<int>(100, 1);
  } catch (std::vector<int> &s) {
    int &x = s[50];
    try {
      throw;
    } catch (std::vector<int> &t) {
      t = std::vector<int>();
      r = x;
    }
  }
  return r;
}
