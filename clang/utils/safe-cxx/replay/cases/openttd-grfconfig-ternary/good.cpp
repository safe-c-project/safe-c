// project: OpenTTD
// ref: https://github.com/OpenTTD/OpenTTD/commit/3b3c9c1c3a5ca30f42146c6feb1c9f2a4552ec65
// fix: make both arms views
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
  std::string_view shown = filename.empty() ? std::string_view(item.name) : filename;
  return slashes(shown);
}

int main() {
  IniItem item{std::string("newgrf/a-very-long-directory/with-a-set.grf")};
  std::size_t a = report(item, "");
  std::size_t b = report(item, "newgrf/another-very-long-directory/set.grf");
  std::printf("%zu %zu\n", a, b);
}
