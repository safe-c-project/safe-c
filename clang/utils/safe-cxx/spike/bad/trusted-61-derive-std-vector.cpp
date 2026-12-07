// expect: a base of an __unsafe class that is not __unsafe
// An __unsafe class may not derive from a std type: its members would give
// the object borrows the checker never sees (push_back of a view).
#include <string>
#include <string_view>
#include <vector>
class __unsafe Bag : public std::vector<std::string_view> {};
int main() {
  Bag b;
  {
    std::string s(50, 'x');
    b.push_back(s);
  }
  return b[0][10];
}
