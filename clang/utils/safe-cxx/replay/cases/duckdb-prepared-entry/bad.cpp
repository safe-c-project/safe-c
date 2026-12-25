// project: DuckDB
// ref: https://github.com/duckdb/duckdb/commit/3d889e43d625390cc4025a61484391ab7f659bfe
// cause: a cached plan keeps a reference to a catalog entry that a later statement drops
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
  explicit Plan(const TableEntry &entry) : entry_(entry) {}
  std::size_t execute() const {
    std::size_t n = 0;
    for (const std::string &c : entry_.columns) n += c.size();
    return n;
  }

private:
  const TableEntry &entry_;
};

int main() {
  Catalog catalog;
  std::string name("integers");
  TableEntry entry;
  entry.columns.push_back(std::string("a_column_with_a_long_name_1"));
  catalog.tables.insert_or_assign(name, entry);
  Plan plan(catalog.tables.at(name));
  std::printf("%zu\n", plan.execute());
  catalog.tables.erase(name);
  std::printf("%zu\n", plan.execute());
}
