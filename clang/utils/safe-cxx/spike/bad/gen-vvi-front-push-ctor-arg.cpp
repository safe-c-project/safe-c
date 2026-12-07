// expect: the range-for loop's iterator points into 'X', which a later call may move or fr
// type=vvi borrow=front change=h_push alias=direct use=2
#include <algorithm>
#include <cstdio>
#include <span>
#include <utility>
#include <vector>
template <class C> C &id(C &c) { return c; }
template <class C> void h_ref(C &c) { c = C(); }
template <class C> void h_clear(C &c) { c.clear(); }
template <class T> void h_span(std::span<T> s) {
  for (auto &e : s) {
    auto t = std::move(e);
  }
}
template <class It> void h_iter(It f, It l) {
  for (; f != l; ++f) {
    auto t = std::move(*f);
  }
}
template <class C, class V> void h_push(C &c, V v) { c.push_back(v); }
int main() {
  std::vector<std::vector<int>> X = {{1, 2, 3, 4, 5, 6, 7, 8},
                                     {9, 10, 11, 12, 13, 14, 15, 16},
                                     {17, 18, 19, 20}};
  std::vector<std::vector<int>> Y = {{99, 98}};
  auto &r = X.front();
  h_push(X, std::vector<int>{9, 9, 9});
  int s = 0;
  for (int v : r)
    s += v;
  std::printf("%d\n", s);
  return 0;
}
