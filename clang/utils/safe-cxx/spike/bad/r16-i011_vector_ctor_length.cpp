// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <cstdio>
#include <stdexcept>
#include <vector>
int main(int argc, char **) {
  std::vector<int> v(40, 2);
  int &r = v[0];
  size_t n = (size_t)-1 / (size_t)argc;
  try {
    v = std::vector<int>();
    std::vector<int> w(n);
  } catch (const std::length_error &e) {
    std::vector<int> f(40, 9);
    printf("%d\n", r);
  }
}
