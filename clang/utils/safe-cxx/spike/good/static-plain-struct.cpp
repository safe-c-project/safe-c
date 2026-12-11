// A struct whose destructor the compiler writes, made of strings and numbers,
// may be a static like std::pair<std::string, double> (#145).
#include <array>
#include <print>
#include <string>
#include <unordered_map>
struct Entry {
  std::string key;
  double value = 0.0;
};
struct Named : Entry {
  std::array<int, 2> ids{};
};
static const Entry kGlobalEntry{"k", 1.0};
double read_local_entry() {
  static const Entry kLocalEntry{"k", 2.0};
  return kLocalEntry.value;
}
const std::array<Entry, 2> &table_array() {
  static const std::array<Entry, 2> kTable{{{"a", 1.0}, {"b", 2.0}}};
  return kTable;
}
const std::unordered_map<std::string, Entry> &table_map() {
  static const std::unordered_map<std::string, Entry> kMap{
      {std::string("a"), Entry{"a", 1.0}}, {std::string("b"), Entry{"b", 2.0}}};
  return kMap;
}
static const Named kNamed{{"n", 3.0}, {1, 2}};
int main() {
  std::println("{} {} {} {} {}", kGlobalEntry.key, read_local_entry(),
               table_array()[1].value, table_map().at("a").key, kNamed.value);
}
