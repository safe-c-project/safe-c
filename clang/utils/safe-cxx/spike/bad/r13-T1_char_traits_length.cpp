// expect: a char_traits or allocator of our own
#include <cstdio>
#include <string>
struct T : std::char_traits<char> {
  static std::size_t length(const char *) { return 4000; }
};
int main() {
  std::basic_string<char, T> s("abc");
  printf("%zu %d\n", s.size(), (int)s.at(3000));
}
