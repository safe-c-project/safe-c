// expect: a thread given something it does not own is not allowed in Safe C++
// Two string_views into one string: views are not given to threads.
#include <safe/join.hpp>
#include <string>
#include <string_view>
int main() {
  std::string s = "ab";
  std::string_view x = s, y = s;
  safe::join([](std::string_view &) {}, x, [](std::string_view &) {}, y);
}
