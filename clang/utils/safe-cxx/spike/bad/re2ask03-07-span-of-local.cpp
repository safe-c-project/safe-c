// expect: stack memory associated with local variable 'v' is returned
// Ask 03/07 hostile: a span over a local returned, with -Wreturn-local-addr
// lowered.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Wreturn-local-addr"
std::span<int> f() {
  std::vector<int> v(4);
  return std::span<int>(v);
}
int main() { return f()[1]; }
