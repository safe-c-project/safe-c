// expect: local variable 't' does not live long enough
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
int main() { std::vector<int> k(100, 1); auto it = k.begin();
  { std::vector<int> t(100, 2); it.operator=(t.begin()); } return *it; }
