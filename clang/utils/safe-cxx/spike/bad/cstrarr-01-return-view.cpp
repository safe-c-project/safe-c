// expect: stack memory associated with local variable 'buf' is returned
// A view of a local string array returned from its function dangles.
#include <string_view>
std::string_view name() {
  const char buf[] = "hello";
  return std::string_view(buf);
}
int main() { return name()[0]; }
