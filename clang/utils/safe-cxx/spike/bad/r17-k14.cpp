// expect: a structured binding through a get<> of our own
#include <cstdio>
#include <tuple>
#include <vector>
struct P {
  std::vector<int> w{1, 2, 3};
};
template <size_t I> const int &get(const P &p) { return p.w[I]; }
template <> struct std::tuple_size<P> : std::integral_constant<size_t, 2> {};
template <size_t I> struct std::tuple_element<I, P> {
  using type = const int &;
};
int main() {
  P p;
  auto &[a, b] = p;
  p.w = std::vector<int>{};
  printf("%d\n", a);
  return 0;
}
