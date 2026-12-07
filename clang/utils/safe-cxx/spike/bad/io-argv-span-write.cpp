// Writing through a span of argv leaves a dangling pointer in argv.
#include <span>
#include <string>
int main(int argc, char **argv) {
  std::span<char *> a(argv, argc);
  {
    std::string t = "temporary";
    a[0] = t.data();
  }
  std::string first = a[0];
  return (int)first.size();
}
