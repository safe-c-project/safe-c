// project: LibRaw
// ref: https://github.com/LibRaw/LibRaw/commit/f0c505a3e5d47989a5f69be2d0d4f250af6b1a6c
// fix: CVE-2018-10529: check the offsets
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct PropertyOffsets {
  std::uint32_t name = 0;
  std::uint32_t value = 0;
};
struct PropertyList {
  std::vector<std::uint16_t> data;
  std::vector<PropertyOffsets> table;
};

std::string read_text(const std::vector<std::uint16_t> &data, std::size_t at) {
  std::string text;
  while (data[at] != 0 && text.size() < 99) text.push_back(static_cast<char>(data[at++]));
  return text;
}

unsigned load_properties(const PropertyList &list) {
  unsigned found = 0;
  if (list.data.size() < 2 || list.data.back() != 0) throw std::runtime_error("corrupt file");
  for (const PropertyOffsets &p : list.table) {
    if (p.name > list.data.size() - 2 || p.value > list.data.size() - 2) throw std::runtime_error("corrupt file");
    if (read_text(list.data, p.name) == "ISO" && !read_text(list.data, p.value).empty()) found++;
  }
  return found;
}

int main() {
  PropertyList list;
  for (char c : std::string("ISO 100 ")) list.data.push_back(c == ' ' ? 0 : static_cast<std::uint16_t>(c));
  list.table.push_back(PropertyOffsets{0, 4});
  list.table.push_back(PropertyOffsets{0, 60});
  try {
    std::printf("%u\n", load_properties(list));
  } catch (const std::runtime_error &e) {
    std::printf("%s\n", e.what());
  }
}
