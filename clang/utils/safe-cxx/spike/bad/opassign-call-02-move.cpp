// expect: local variable 't' does not live long enough
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
int main() { std::string k(100, 'k'); std::string_view a = k;
  { std::string t(100, 't'); std::string_view b = t; a.operator=(std::move(b)); } return a[0]; }
