// project: SerenityOS
// ref: https://github.com/SerenityOS/serenity/commit/3eabeaa1982d17f7100a705966d169ffe0029faa
// cause: a vector of views collects strings that are temporaries in each iteration
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

std::string normalize(const std::string &path) {
  std::string out("/normalized");
  out += path;
  return out;
}

int main() {
  std::vector<std::string> base_paths;
  base_paths.push_back(std::string("/usr/share/interfaces/web"));
  base_paths.push_back(std::string("/usr/share/interfaces/worker"));
  std::vector<std::string_view> lexical_bases;
  for (const std::string &base : base_paths) {
    std::string lexical = normalize(base);
    lexical_bases.push_back(lexical);
  }
  std::size_t slashes = 0;
  for (std::string_view b : lexical_bases)
    for (char c : b)
      if (c == '/') ++slashes;
  std::printf("%zu\n", slashes);
}
