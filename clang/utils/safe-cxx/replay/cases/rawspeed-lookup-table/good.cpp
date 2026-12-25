// project: RawSpeed
// ref: https://github.com/darktable-org/rawspeed/commit/dbe7591e54bad5e6430d38be6bed051582da76b9
// fix: CVE-2018-25017: refuse a longer table
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

constexpr std::size_t kTableSize = 65536;

class TableLookUp {
public:
  explicit TableLookUp(std::size_t tables) : ntables(tables), storage(tables * kTableSize) {}

  void set_table(std::size_t n, const std::vector<std::uint16_t> &table) {
    if (table.size() >= kTableSize) throw std::runtime_error("Table lookup is unsupported");
    if (n >= ntables) throw std::runtime_error("no such table");
    const std::size_t base = n * kTableSize;
    for (std::size_t i = 0; i < table.size(); i++) storage[base + i] = table[i];
    for (std::size_t i = table.size(); i < kTableSize; i++) storage[base + i] = table.back();
  }
  std::uint16_t get(std::size_t n, std::uint16_t v) const { return storage[n * kTableSize + v]; }

private:
  std::size_t ntables = 0;
  std::vector<std::uint16_t> storage;
};

int main() {
  TableLookUp lookup(1);
  std::vector<std::uint16_t> curve(70000, 12);
  try {
    lookup.set_table(0, curve);
    std::printf("%d\n", lookup.get(0, 5));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
