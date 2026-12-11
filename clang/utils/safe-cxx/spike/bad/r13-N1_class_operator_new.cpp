// expect: an operator new or operator delete of our own
#include <array>
#include <cstdio>
#include <memory>
#include <new>
struct D {
  std::array<long, 16> v{};
  static void *operator new(std::size_t) { return ::operator new(8); }
  static void operator delete(void *) noexcept {}
};
int main() {
  auto d = std::make_unique<D>();
  d->v[15] = 7;
  printf("%ld\n", d->v[15]);
}
