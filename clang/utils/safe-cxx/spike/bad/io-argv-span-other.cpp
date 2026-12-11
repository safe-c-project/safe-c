// expect: a raw pointer handed to std::span
// A span over a char** that is not main's argv: nothing says it has argc entries.
#include <span>
#include <string>
int run(int argc, char **argv) {
  std::span<char *> a(argv, argc);
  std::string first = a[0];
  return (int)first.size();
}
int main(int argc, char **argv) { return run(argc + 1, nullptr); }
