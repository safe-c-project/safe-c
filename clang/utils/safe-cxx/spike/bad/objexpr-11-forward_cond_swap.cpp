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
int main(int argc, char**) { std::vector<std::string_view> a, b; { std::string s(40, 0x61); std::vector<std::string_view> t; t.push_back(s); std::forward<std::vector<std::string_view>&>(argc ? a : b).swap(t); } return a.empty() ? 0 : a[0][0]; }
