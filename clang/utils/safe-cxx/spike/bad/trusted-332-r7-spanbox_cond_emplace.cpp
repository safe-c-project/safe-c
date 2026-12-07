// expect: local variable 'vi' does not live long enough
// Round 7: a container gains borrows through an object expression that is not its variable (?:, comma, cast, std::forward); they go to every object it may denote.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Views a span of ints.
class __unsafe SpanBox {
  std::span<const int> s_;
public:
  __unsafe explicit SpanBox(std::span<const int> s) : s_(s) {}
  SpanBox(const SpanBox&) = default; SpanBox& operator=(const SpanBox&) = default;
  __unsafe int first() const { return s_.empty() ? -1 : s_[0]; }
};
int main(int argc, char**) { std::vector<SpanBox> a, b; { std::vector<int> vi(4, 3); (argc ? a : b).emplace_back(vi); } return a[0].first(); }
