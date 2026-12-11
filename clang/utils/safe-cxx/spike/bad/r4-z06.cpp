// expect: capturing 'this' in a non-const method
#include <cstdio>
#include <vector>
int grow(std::vector<int> &v, const int &r) {
  v.assign(1000, 2);
  return r;
}

struct S {
  std::vector<int> v = std::vector<int>(4, 1);
  int x = [this] {
    int &r = v[0];
    v.assign(1000, 2);
    return r;
  }();
};
int main() {
  S s;
  std::printf("%d\n", s.x);
}
