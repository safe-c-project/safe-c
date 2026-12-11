// expect: local variable 't' does not live long enough
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
int main() { std::vector<int> k(100, 1); std::span<int> a = k;
  { std::vector<int> t(100, 2); a.operator=(std::span<int>(t)); } return a[0]; }
