// expect: assigning a view through a reference
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#define LONG "a string long enough to live on the heap, not inline"
template <typename T> T &&pass(T &&x) { return std::forward<T>(x); }
int main() {
  std::string keep = LONG;
  std::string_view sv = keep;
  {
    std::string local = LONG;
    pass(sv) = local;
  }
  return sv[0];
}
