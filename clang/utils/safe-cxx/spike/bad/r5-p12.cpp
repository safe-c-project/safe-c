// expect: catching by non-const reference
#include <exception>
#include <vector>
int main() {
  int r = 0;
  std::exception_ptr ep;
  try {
    throw std::vector<int>(100, 1);
  } catch (...) {
    ep = std::current_exception();
  }
  try {
    std::rethrow_exception(ep);
  } catch (std::vector<int> &a) {
    const int &x = a[50];
    try {
      std::rethrow_exception(ep);
    } catch (std::vector<int> &b) {
      b.clear();
      b.shrink_to_fit();
      r = x;
    }
  }
  return r;
}
