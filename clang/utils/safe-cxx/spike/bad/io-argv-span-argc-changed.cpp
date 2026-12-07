// argc is changed before the span is made: it no longer counts argv.
#include <span>
#include <string>
int main(int argc, char **argv) {
  argc += 5;
  std::span<char *> a(argv, argc);
  std::string last = a[a.size() - 1];
  return (int)last.size();
}
