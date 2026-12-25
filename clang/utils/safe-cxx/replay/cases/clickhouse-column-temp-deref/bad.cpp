// project: ClickHouse
// ref: https://github.com/ClickHouse/ClickHouse/commit/6ae4d7d4104568c6b39ffe9c095d610e47f42bfd
// cause: a reference to the object behind a returned smart pointer is kept after the temporary pointer dies
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct Column {
  std::vector<std::string> rows;
};

std::unique_ptr<Column> convert_to_full(const std::string &value, int rows) {
  auto c = std::make_unique<Column>();
  for (int i = 0; i < rows; ++i) c->rows.push_back(value);
  return c;
}

std::size_t concat_size(const Column &c) {
  std::size_t n = 0;
  for (const std::string &r : c.rows) n += r.size();
  return n;
}

int main() {
  std::string format("a constant format column value %s-%s");
  const Column &format_col = *convert_to_full(format, 4);
  std::printf("%zu\n", concat_size(format_col));
}
