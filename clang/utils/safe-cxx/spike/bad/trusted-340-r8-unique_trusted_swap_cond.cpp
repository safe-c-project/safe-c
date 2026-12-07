// expect: local variable 's' does not live long enough
// Round 8: a conversion temporary made inside a library build, or borrows added through an object expression that is not the variable.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Streaming parser that keeps the last chunk.
class __unsafe Parser {
  std::string_view last_;
public:
  Parser() = default;
  __unsafe void feed(std::string_view c) { last_ = c; }
  __unsafe char peek() const { return last_.empty() ? 0 : last_[0]; }
};
int main(int argc, char**) { std::unique_ptr<Parser> a, b; { std::string s(40, 0x61); auto t = std::make_unique<Parser>(); t->feed(s); (argc ? a : b).swap(t); } return a ? a->peek() : 0; }
