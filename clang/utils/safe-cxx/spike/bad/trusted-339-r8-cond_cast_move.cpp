// expect: local variable 's' does not live long enough
// Round 8: a conversion temporary made inside a library build, or borrows added through an object expression that is not the variable.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
int main(int argc, char**) { std::optional<std::string_view> a, b; { std::string s(40, 0x61); static_cast<std::optional<std::string_view>&>(argc ? a : b).emplace(s); } return a ? (*a)[0] : 0; }
