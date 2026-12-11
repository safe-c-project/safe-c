// expect: local variable 'l' does not live long enough
// The view of the guarded string outlives the guard: read after the unlock,
// while another thread may be writing the string.
#include <safe/guarded.hpp>
#include <string>
#include <string_view>
int main() {
  safe::guarded<std::string> g(std::string("text"));
  std::string_view v;
  {
    auto l = g.lock();
    v = l.get();
  }
  return static_cast<int>(v.size());
}
