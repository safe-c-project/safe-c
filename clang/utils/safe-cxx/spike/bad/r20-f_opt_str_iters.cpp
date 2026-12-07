// expect: a pointer, string literal or iterator forwarded to a constructor
#include <algorithm>
#include <array>
#include <bitset>
#include <cstdio>
#include <deque>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <queue>
#include <ranges>
#include <set>
#include <span>
#include <stack>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
int main() {
  std::string a(3, 'a'), b(300, 'b');
  std::optional<std::string> o(std::in_place, a.begin(), b.end());
  return o->size();
}
