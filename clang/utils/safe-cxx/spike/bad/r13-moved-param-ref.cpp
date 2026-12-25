// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
static constexpr char L[] = "a long string that lives on the heap, not inline";
struct S { int k = 0; const std::string &f(std::string &a) const { std::string t = std::move(a); a = t + "x"; return a; } };
int main() { S s; std::string_view r; { std::string z = L; r = s.f(z); } std::printf("%c\n", r[0]); }
