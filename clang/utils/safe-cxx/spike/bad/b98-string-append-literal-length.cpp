// expect: raw pointer passed to unchecked library function 'append'; pass the literal as std::string_view
#include <string>
int main() {
  std::string s;
  s.append("ab", 10);
  return (int)s.size();
}
