// expect: local variable 's' does not live long enough
// Round 7: a container gains borrows through an object expression that is not its variable (?:, comma, cast, std::forward); they go to every object it may denote.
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
int main(int argc, char**) { std::unique_ptr<Parser> a = std::make_unique<Parser>(), b; { std::string s(40, 'a'); auto t = std::make_unique<Parser>(); t->feed(s); (argc ? a : b).swap(t); } return a->peek(); }
