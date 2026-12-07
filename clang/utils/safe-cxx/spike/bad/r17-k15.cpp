// expect: a structured binding through a get<> of our own
#include <cstdio>
#include <span>
#include <tuple>
#include <vector>
struct P {
  std::vector<int> w{1, 2, 3};
  template <size_t I> std::span<const int> get() const {
    return std::span<const int>(w);
  }
};
template <> struct std::tuple_size<P> : std::integral_constant<size_t, 1> {};
template <size_t I> struct std::tuple_element<I, P> {
  using type = std::span<const int>;
};
int main() {
  P p;
  auto &[a] = p;
  p.w = std::vector<int>{};
  printf("%d\n", a[0]);
  return 0;
}
