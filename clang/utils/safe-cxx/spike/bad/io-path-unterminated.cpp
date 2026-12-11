// expect: a char array that may lack a terminator handed to std::filesystem::path
// A char array without a terminator: path reads past it.
#include <filesystem>
int main() {
  const char name[3] = {'a', 'b', 'c'};
  std::filesystem::path p(name);
  return (int)p.string().size();
}
