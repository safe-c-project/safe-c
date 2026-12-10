// expect: raw pointer passed to unchecked library function 'basic_string'; only a strin
#include <string>
int main(int argc, char *argv[]) {
  std::string s(*(argv + 1));
  return argc + (int)s.size();
}
