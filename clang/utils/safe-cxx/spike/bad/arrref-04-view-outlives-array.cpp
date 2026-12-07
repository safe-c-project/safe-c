// expect: stack memory associated with local variable 'a' is returned
// A string_view of a prefix of a local array may not outlive the array.
#include <string_view>
std::string_view keep() {
  const char a[6] = {'h', 'e', 'l', 'l', 'o', 0};
  return std::string_view(a, 5);
}
int main() { return keep()[2]; }
