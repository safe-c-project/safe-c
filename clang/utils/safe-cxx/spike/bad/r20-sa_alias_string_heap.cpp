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
  std::shared_ptr<const char> q;
  {
    auto p = std::make_unique<std::string>(40, 'a');
    q = std::shared_ptr<const char>(std::shared_ptr<const int>(), p->c_str());
  }
  std::string x(40, 'z');
  if (q)
    return *q;
  return 0;
}
