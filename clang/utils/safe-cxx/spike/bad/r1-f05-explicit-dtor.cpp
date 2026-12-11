// expect: calling a destructor by hand
#include <string>
int main() {
  std::string s(100, 'a');
  s.~basic_string();
  return 0;
}
