// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/6c2ed0f51b87028e66ac8579f54d6aab801a3391
// cause: a view of the current token's text is kept while the token variable is reassigned
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

struct Token {
  std::string text;
  bool is_ident = false;
};
class TokenStream {
public:
  explicit TokenStream(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
  Token next() {
    Token t = tokens_.at(at_);
    ++at_;
    return t;
  }

private:
  std::vector<Token> tokens_;
  std::size_t at_ = 0;
};

int main() {
  std::vector<Token> tokens;
  tokens.push_back(Token{std::string("a-very-long-namespace-prefix-token"), true});
  tokens.push_back(Token{std::string("url(http://www.example.org/2000/svg/with/a/long/path/to/hold)"), false});
  TokenStream stream(tokens);
  Token token = stream.next();
  std::optional<std::string_view> prefix;
  if (token.is_ident) {
    prefix = token.text;
    token = stream.next();
  }
  std::string shown;
  if (prefix) shown = *prefix;
  std::printf("%s\n", shown.c_str());
}
