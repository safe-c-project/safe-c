// expect: an operator new or operator delete of our own
#include <array>
#include <cstdio>
#include <memory>
#include <new>
#include <vector>
void *operator new(std::size_t n, std::align_val_t) {
  return ::operator new(n / 8);
}
void operator delete(void *, std::align_val_t) noexcept {}
struct alignas(64) D {
  std::array<long, 16> v{};
};
int main() {
  auto d = std::make_unique<D>();
  d->v[15] = 1;
  std::vector<D> w(1);
  w[0].v[15] = 2;
  printf("%ld\n", d->v[15]);
}
