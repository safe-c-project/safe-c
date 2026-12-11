// expect: local variable 'sh' does not live long enough
// Round 7: the library converts the argument to a temporary for a constructor reference parameter; the element keeps a temporary that dies with the call.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
struct [[gsl::Pointer]] V { const int& r; explicit V(const int& x [[clang::lifetimebound]]) : r(x) {} int get() const { return r; } };
int main() { short sh = 5; std::vector<V> v; v.emplace_back(sh); return v[0].get(); }
