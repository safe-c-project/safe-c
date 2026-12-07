// expect: a field without a default value ('x')
#include <array>
#include <cstdio>
#include <memory>
#include <vector>
struct Pad {
  std::array<unsigned char, 200000> bytes{};
};
struct B {
  int x;
  B(int a) : x(a) {}
};
struct D : B {
  using B::B;
  bool flag;
  Pad pad;
};
int main() {
  {
    std::vector<unsigned char> g(200100, 0xBE);
  }
  auto d = std::make_unique<D>(1);
  std::vector<long> a(2, 0);
  a[d->flag] = 1;
  printf("%ld %ld\n", a[0], a[1]);
}
