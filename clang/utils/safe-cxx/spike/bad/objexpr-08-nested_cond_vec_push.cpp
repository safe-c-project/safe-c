// expect: local variable 's' does not live long enough
// Round 7: a container gains borrows through an object expression that is not its variable (?:, comma, cast, std::forward); they go to every object it may denote.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
int main(int argc, char**) { std::vector<std::string_view> a, b, c; { std::string s(40, 'a'); (argc > 5 ? c : (argc ? a : b)).push_back(s); } return a[0][0]; }
