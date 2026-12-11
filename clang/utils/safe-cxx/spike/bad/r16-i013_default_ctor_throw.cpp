// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <cstdio>
#include <vector>
struct T {
  int k = 1;
  T() {
    if (k)
      throw 1;
  }
};
int main() {
  std::vector<int> v(40, 2);
  int &r = v[0];
  try {
    v = std::vector<int>();
    T t;
  } catch (int) {
    std::vector<int> f(40, 9);
    printf("%d\n", r);
  }
}
