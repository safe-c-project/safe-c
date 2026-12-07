// expect: a raw pointer handed to std::shared_ptr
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
struct S {
  std::shared_ptr<const char> p;
};
int main() {
  S x;
  {
    std::string s(40, 'a');
    x = S{{std::shared_ptr<const int>(), s.c_str()}};
  }
  if (x.p)
    return *x.p;
  return 0;
}
