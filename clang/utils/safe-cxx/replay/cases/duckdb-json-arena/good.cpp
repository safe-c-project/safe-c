// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/122384a7f5f51c18d2940957f7adcd923bce9ea2
// fix: the arena outlives the result
#include <cstdio>
#include <memory_resource>
#include <string>
#include <vector>

std::pmr::vector<int> cast_list(const std::string &json, std::pmr::memory_resource *arena [[clang::lifetimebound]]) {
  std::pmr::vector<int> out(arena);
  int value = 0;
  for (char c : json) {
    if (c >= '0' && c <= '9') value = value * 10 + (c - '0');
    if (c == ',' || c == ']') {
      out.push_back(value);
      value = 0;
    }
  }
  return out;
}

std::vector<int> try_cast(const std::string &json) {
  std::pmr::monotonic_buffer_resource local;
  std::pmr::vector<int> list = cast_list(json, &local);
  std::vector<int> owned;
  for (int v : list) owned.push_back(v);
  return owned;
}

int main() {
  auto list = try_cast(std::string("[10,20,30,40]"));
  int total = 0;
  for (int v : list) total += v;
  std::printf("%d\n", total);
}
