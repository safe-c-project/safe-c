// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/c1c4bb0cf9e076aafaf4ff3515556ef9faf906f3
// fix: CVE-2020-1900: reserve the full size before the first property is added
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Property {
  std::string name;
  std::string value;
};

struct Unserializer {
  std::vector<Property> properties;

  std::size_t unserialize(const std::vector<std::string> &names) {
    std::vector<std::size_t> seen;
    properties.reserve(names.size());
    for (const std::string &name : names) {
      properties.push_back(Property{name, std::string("a value that is stored on the heap")});
      seen.push_back(properties.size() - 1);
    }
    // A back reference "R:1;" names the first value.
    return properties.at(seen.front()).value.size();
  }
};

int main() {
  Unserializer unserializer;
  std::vector<std::string> names;
  for (int i = 0; i < 20; i++) names.push_back(std::string("dynamic") + std::to_string(i));
  std::printf("%zu\n", unserializer.unserialize(names));
}
