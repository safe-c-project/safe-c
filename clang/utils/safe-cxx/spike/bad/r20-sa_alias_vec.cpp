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
int main() {
  std::vector<std::shared_ptr<const char>> v;
  {
    std::string s(40, 'a');
    v.push_back(
        std::shared_ptr<const char>(std::shared_ptr<const int>(), s.c_str()));
  }
  if (v[0])
    return *v[0];
  return 0;
}
