// expect: a parameter that is a non-const reference to a reference, pointer, view or iterator
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#define LONG "a string long enough to live on the heap, not inline"
template <typename T> void alias(T &&sv) {
  std::string local = LONG;
  auto &r = sv;
  r = local;
}
int main() {
  std::string keep = LONG;
  std::string_view sv = keep;
  alias(sv);
  return sv[0];
}
