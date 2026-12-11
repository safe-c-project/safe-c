// main's arguments as a std::span over argv and argc, read into strings.
// run: one two
#include <cstdio>
#include <span>
#include <string>
#include <string_view>
int main(int argc, char **argv) {
  std::span<char *> a(argv, argc);
  std::string first = a[0];
  std::size_t total = 0;
  for (std::string_view s : std::span(argv, argc))
    total += s.size();
  for (const char *s : a)
    total += std::string(s).size();
  std::printf("%zu %zu %s\n", a.size(), total, first.c_str());
  return 0;
}
