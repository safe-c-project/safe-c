// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/a56c4229affdefb768a45e2c9cddb62646ca4f74
// cause: a reference to a subquery's local map is pushed on a long-lived stack and never popped
#include <cstdio>
#include <span>
#include <string>
#include <vector>

using Names = std::vector<std::string>;

int main() {
  Names outer;
  outer.push_back(std::string("outer_common_table_expression"));
  std::vector<std::span<const std::string>> stored_ctes;
  stored_ctes.push_back(std::span<const std::string>(outer));
  for (int subquery = 0; subquery < 2; ++subquery) {
    Names inner;
    inner.push_back(std::string("inner_common_table_expression_") + std::to_string(subquery));
    stored_ctes.push_back(std::span<const std::string>(inner));
    std::printf("visible %zu\n", stored_ctes.size());
  }
  for (std::span<const std::string> ctes : stored_ctes)
    for (const std::string &name : ctes) std::printf("%s\n", name.c_str());
}
