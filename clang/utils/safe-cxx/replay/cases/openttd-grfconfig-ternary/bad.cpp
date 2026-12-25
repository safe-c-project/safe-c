// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/3b3c9c1c3a5ca30f42146c6feb1c9f2a4552ec65
// cause: the two arms of ?: have different string types, so the result is a temporary that a view outlives
#include <cstdio>
#include <string>
#include <string_view>

struct IniItem {
  std::string name;
};

std::size_t slashes(std::string_view s) {
  std::size_t n = 0;
  for (char c : s)
    if (c == '/') ++n;
  return n;
}

std::size_t report(const IniItem &item, std::string_view filename) {
  std::string_view shown = filename.empty() ? item.name : std::string(filename);
  return slashes(shown);
}

int main() {
  IniItem item{std::string("newgrf/a-very-long-directory/with-a-set.grf")};
  std::size_t a = report(item, "");
  std::size_t b = report(item, "newgrf/another-very-long-directory/set.grf");
  std::printf("%zu %zu\n", a, b);
}
