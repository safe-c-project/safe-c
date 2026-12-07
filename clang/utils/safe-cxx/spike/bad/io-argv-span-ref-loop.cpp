// A non-const reference loop variable writes argv's elements.
#include <span>
#include <string>
int main(int argc, char **argv) {
  std::string t = "x";
  for (char *&s : std::span(argv, argc))
    s = t.data();
  return 0;
}
