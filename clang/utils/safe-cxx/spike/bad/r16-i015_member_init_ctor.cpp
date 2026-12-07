// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <cstdio>
#include <vector>
struct T {
  int k = 1;
  T(int a) : k(a) {
    if (k)
      throw 1;
  }
};
struct U {
  std::vector<int> v;
  T t;
  U(std::vector<int> &src) : v(std::move(src)), t(1) {}
};
int main() {
  std::vector<int> v(40, 2);
  int &r = v[0];
  try {
    U u(v);
  } catch (int) {
    std::vector<int> f(40, 9);
    printf("%d %zu\n", r, v.size());
  }
}
