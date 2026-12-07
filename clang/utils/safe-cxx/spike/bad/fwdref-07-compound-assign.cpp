// expect: the borrows 'it' holds are not followed across a call that changes 'it'; a funct
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#define LONG "a string long enough to live on the heap, not inline"
template <typename It> void jump(It &&it) { it += 5; }
int main() {
  std::vector<int> v{1, 2};
  auto it = v.begin();
  jump(it);
  return *it;
}
