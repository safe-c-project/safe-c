#include <array>
struct S {
  std::array<int, 100> a{};
};
int peek(const S &s) { return s.a[99]; }
