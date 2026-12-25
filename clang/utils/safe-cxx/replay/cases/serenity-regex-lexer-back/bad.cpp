// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/8284f878673cf2419a707c25f3eaf45aeb0229cb
// cause: stepping back by zero at the end of the input re-reads one character past it
#include <cstdio>
#include <span>
#include <vector>

class Lexer {
public:
  explicit Lexer(std::span<const char> source) : source_(source) {}
  char consume() {
    char c = current_;
    ++position_;
    current_ = position_ < source_.size() ? source_[position_] : '\0';
    return c;
  }
  void back(std::size_t offset) {
    position_ -= offset;
    current_ = source_[position_];
  }
  char current() const { return current_; }

private:
  std::span<const char> source_;
  std::size_t position_ = 0;
  char current_ = '\0';
};

int main() {
  std::vector<char> pattern(8, 'a');
  Lexer lexer{std::span<const char>(pattern)};
  for (int i = 0; i < 8; ++i) lexer.consume();
  lexer.back(0);
  std::printf("%d\n", lexer.current());
}
