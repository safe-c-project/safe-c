// A reference to an array of known bound carries its size in its type: a span
// over it, or a string_view of a constant prefix of it, stays inside.
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
struct W {
  std::string s;
  void write(std::string_view v) { s += v; }
};
template <std::size_t N> void f(W& w, const char (&s)[N]) {
  w.write(std::string_view(s, N - 1));
}
template <std::size_t N> std::size_t g(const char (&s)[N]) {
  std::span<const char, N> sp(s);
  return sp.size();
}
template <std::size_t N> std::size_t h(const char (&s)[N]) {
  auto sp = std::span(s);
  return sp.size();
}
std::size_t whole(const int (&a)[4]) {
  std::string_view none;
  return std::span(a).size() + none.size();
}
int main() {
  W w;
  f(w, "hello");
  const int a[4] = {1, 2, 3, 4};
  return (int)(w.s.size() + g("ab") + h("abc") + whole(a)) - 16;
}
// The whole array, terminator included, is still inside it.
template <std::size_t N> std::string_view all(const char (&s)[N]) {
  return std::string_view(s, N);
}
static_assert(sizeof(char) == 1);
std::size_t use_all() { return all("xy").size(); }
