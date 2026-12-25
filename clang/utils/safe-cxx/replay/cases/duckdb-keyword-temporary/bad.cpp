// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/ff0409dcbbf74f4ee3d0a44b630d0050bb47b22f
// cause: a parse result keeps a reference to its text and is built from a temporary string
#include <cstdio>
#include <string>

class KeywordParseResult {
public:
  KeywordParseResult(const std::string &keyword, int offset) : keyword_(keyword), offset_(offset) {}
  std::size_t length() const { return keyword_.size() + static_cast<std::size_t>(offset_); }

private:
  const std::string &keyword_;
  int offset_ = 0;
};

std::string lower(const std::string &s) {
  std::string out;
  for (char c : s) out.push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c);
  return out;
}

int main() {
  std::string token("MATERIALIZED_COMMON_TABLE_EXPRESSION");
  KeywordParseResult result(lower(token), 2);
  std::printf("%zu\n", result.length());
}
