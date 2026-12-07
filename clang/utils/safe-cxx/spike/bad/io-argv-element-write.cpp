// expect: changing or binding a reference to argv[i]
// argv[0] is set to a string that dies; argv[0] is later read as a C string.
#include <string>
int main(int argc, char *argv[]) {
  {
    std::string t = "abc";
    argv[0] = t.data();
  }
  std::string s(argv[0]);
  return (int)s.size() + argc;
}
