// expect: temporary object does not live long enough
// Ask 09 hostile: a view of a temporary taken in a loop body statement.
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::string_view v;
  for (int i = 0; i < 2; ++i)
    v = std::string(40, 0x61);
  return v[3];
}
