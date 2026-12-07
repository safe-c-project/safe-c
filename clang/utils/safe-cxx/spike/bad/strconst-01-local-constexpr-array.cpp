// expect: stack memory associated with local variable 'a' is returned
// A constexpr char array that is not static lives on the stack: a view of it
// dangles once the function returns, unlike a view of a literal.
#include <string_view>
std::string_view name() {
  constexpr char a[] = "local constant";
  return a;
}
int main() { return name()[3]; }
