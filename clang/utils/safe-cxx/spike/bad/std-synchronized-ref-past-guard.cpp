// expect: local variable 'r' does not live long enough
// The view of the string outlives the read guard: read after the unlock,
// while a writer may be changing the string.
#include <safe/synchronized.hpp>
#include <string>
#include <string_view>
int main() {
  safe::synchronized<std::string> g(std::string("text"));
  std::string_view v;
  {
    auto r = g.read();
    v = r.get();
  }
  return static_cast<int>(v.size());
}
