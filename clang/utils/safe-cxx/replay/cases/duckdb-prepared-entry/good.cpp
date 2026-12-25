// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/3d889e43d625390cc4025a61484391ab7f659bfe
// fix: the plan stores the name and binds again
#include <cstdio>
#include <map>
#include <string>
#include <vector>

struct TableEntry {
  std::vector<std::string> columns;
};
struct Catalog {
  std::map<std::string, TableEntry> tables;
};

class Plan {
public:
  explicit Plan(std::string table) : table_(std::move(table)) {}
  std::size_t execute(const Catalog &catalog) const {
    std::size_t n = 0;
    if (!catalog.tables.contains(table_)) return n;
    for (const std::string &c : catalog.tables.at(table_).columns) n += c.size();
    return n;
  }

private:
  std::string table_;
};

int main() {
  Catalog catalog;
  std::string name("integers");
  TableEntry entry;
  entry.columns.push_back(std::string("a_column_with_a_long_name_1"));
  catalog.tables.insert_or_assign(name, entry);
  Plan plan(name);
  std::printf("%zu\n", plan.execute(catalog));
  catalog.tables.erase(name);
  std::printf("%zu\n", plan.execute(catalog));
}
