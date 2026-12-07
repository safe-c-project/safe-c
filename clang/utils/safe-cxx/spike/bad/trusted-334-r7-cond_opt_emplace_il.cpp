// expect: temporary object does not live long enough
// Round 7: a container gains borrows through an object expression that is not its variable (?:, comma, cast, std::forward); they go to every object it may denote.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Views a braced list.
class __unsafe ILV {
  const int* b_; const int* e_;
public:
  __unsafe ILV(std::initializer_list<int> il) : b_(il.begin()), e_(il.end()) {}
  ILV(const ILV&) = default;
  ILV& operator=(const ILV&) = default;
  __unsafe int sum() const { int t = 0; for (const int* p = b_; p != e_; ++p) t += *p; return t; }
};
int main(int argc, char**) { std::optional<ILV> a, b; (argc ? a : b).emplace(std::initializer_list<int>{1, 2, 3}); return a ? a->sum() : 0; }
