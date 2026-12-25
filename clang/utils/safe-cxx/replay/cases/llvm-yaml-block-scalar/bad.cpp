// project: LLVM (Remarks)
// ref: https://github.com/llvm/llvm-project/commit/50bf4f72071041cb2c323196173e7e055c19047c
// cause: a parsed value points into the current document, and advancing to the next document frees it
#include <cstdio>
#include <memory>
#include <string>
#include <string_view>

struct Document {
  std::string text;
};
class RemarkParser {
public:
  explicit RemarkParser(int documents) : left_(documents) {}
  bool advance() {
    if (left_ == 0) return false;
    --left_;
    Document next{std::string("|\n  a block scalar with several lines, number ") + std::to_string(left_)};
    document_ = std::make_unique<Document>(next);
    return true;
  }
  std::string_view value() const { return document_->text; }

private:
  int left_ = 0;
  std::unique_ptr<Document> document_ = std::make_unique<Document>();
};

int main() {
  RemarkParser parser(3);
  std::size_t spaces = 0;
  while (parser.advance()) {
    std::string_view arg = parser.value();
    bool more = parser.advance();
    for (char c : arg)
      if (c == ' ') ++spaces;
    std::printf("%d\n", more ? 1 : 0);
  }
  std::printf("%zu\n", spaces);
}
