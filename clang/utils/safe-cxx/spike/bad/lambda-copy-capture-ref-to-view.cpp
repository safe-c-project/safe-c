// expect: a lambda that borrows and may outlive the call is not allowed
// [sv] of a const& to a string_view copies the view, which still borrows.
#include <string>
#include <string_view>
#include <thread>
void f(const std::string_view &sv) {
  std::jthread t([sv] { (void)sv.size(); });
}
int main() {
  std::string s = "abc";
  f(s);
}
