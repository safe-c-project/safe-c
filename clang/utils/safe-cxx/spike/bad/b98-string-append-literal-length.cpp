// expect: raw pointer passed to unchecked library function 'append'; only a string literal
#include <string>
int main() {
  std::string s;
  s.append("ab", 10);
  return (int)s.size();
}
