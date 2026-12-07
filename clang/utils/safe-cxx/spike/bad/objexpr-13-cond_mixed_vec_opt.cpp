// expect: local variable 's' does not live long enough
// Round 8: borrows added through an object expression that is not the container's variable go to every container it may denote.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
#include <tuple>
#include <deque>
#include <list>
int main(int argc, char**) { std::vector<std::string_view> a, b; std::optional<std::string_view> o; { std::string s(40, 0x61); (argc ? a : b).emplace_back(s); o.emplace(s); } return a.empty() ? 0 : a[0][0]; }
