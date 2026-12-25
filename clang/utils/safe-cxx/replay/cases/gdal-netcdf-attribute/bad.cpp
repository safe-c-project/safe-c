// project: GDAL
// ref: https://github.com/OSGeo/gdal/commit/27b9bf644bcf1208f7d6594bdd104cc8a8bb0646
// cause: CVE-2019-25050: an attribute of any length is read into an array of the maximum name length
#include <array>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

constexpr std::size_t kMaxName = 256;

struct Attribute {
  std::vector<char> text;
};

void get_att_text(const Attribute &attribute, std::span<char> out) {
  for (std::size_t i = 0; i < attribute.text.size(); i++) out[i] = attribute.text[i];
}

std::string attribute_text(const Attribute &attribute) {
  if (attribute.text.empty()) return std::string();
  std::array<char, kMaxName + 1> values = {};
  get_att_text(attribute, values);
  std::string result;
  for (char c : values) {
    if (c == '\0') break;
    result.push_back(c);
  }
  return result;
}

int main() {
  Attribute units;
  units.text = std::vector<char>(12, 'm');
  std::printf("%zu\n", attribute_text(units).size());
  Attribute crafted;
  crafted.text = std::vector<char>(4000, 'g');
  std::printf("%zu\n", attribute_text(crafted).size());
}
