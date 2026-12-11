// A forwarding reference deduced as an iterator lvalue, which the function only reads.
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#define LONG "a string long enough to live on the heap, not inline"
template <typename T> int f(T &&it) { return *it; }
template <typename It>
auto put(It &&out, char c) -> std::remove_cvref_t<It> {
  auto o = out;
  *o = c;
  ++o;
  return o;
}
template <typename It>
auto twice(It &&out, char c) -> std::remove_cvref_t<It> {
  return put(put(out, c), c);
}
int main() {
  std::vector<char> buf(4, '-');
  auto it = buf.begin();
  twice(it, 'x');
  std::vector<int> v{7};
  auto b = v.begin();
  return buf[1] == 'x' && f(b) == 7 ? 0 : 1;
}
