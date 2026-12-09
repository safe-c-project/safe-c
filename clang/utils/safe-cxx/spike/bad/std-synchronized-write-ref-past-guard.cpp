// expect: local variable 'w' does not live long enough
// The writer's reference outlives the write guard: a write after the
// unlock races with readers.
#include <safe/synchronized.hpp>
#include <span>
#include <string>
int main() {
  safe::synchronized<std::string> g(std::string("text"));
  std::span<char> s;
  {
    auto w = g.write();
    s = w.get();
  }
  s[0] = 'T';
  return 0;
}
