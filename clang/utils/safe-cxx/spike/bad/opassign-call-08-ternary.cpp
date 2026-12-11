// expect: assigning a view through a reference
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
int main() { std::string k(100, 'k'); std::string_view a = k, c = k; bool b = k.size() > 3;
  { std::string t(100, 't'); (b ? a : c).operator=(t); } return a[0]; }
