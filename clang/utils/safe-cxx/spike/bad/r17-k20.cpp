// expect: a structured binding through a get<> of our own
#include <cstdio>
#include <tuple>
#include <vector>
struct P {
  std::vector<int> w{1, 2, 3};
  template <size_t I> decltype(auto) get() {
    if constexpr (I == 0)
      return (w);
    else
      return (w[0]);
  }
};
template <> struct std::tuple_size<P> : std::integral_constant<size_t, 2> {};
template <> struct std::tuple_element<0, P> {
  using type = std::vector<int> &;
};
template <> struct std::tuple_element<1, P> {
  using type = int &;
};
int main() {
  P p;
  auto &[vec, first] = p;
  vec = std::vector<int>{};
  printf("%d\n", first);
  return 0;
}
