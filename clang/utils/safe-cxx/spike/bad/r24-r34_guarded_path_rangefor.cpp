// expect: a range-for loop whose iterator holds a borrow inside a class
// Round 24: a range-for loop over std::filesystem::path while the body changes the path.
#include <safe/guarded.hpp>
#include <filesystem>
#include <string>
int main() {
  safe::guarded<std::filesystem::path> g(std::filesystem::path(std::string(64, 'a') + "/" + std::string(64, 'b') + "/c"));
  auto l = g.lock();
  int n = 0;
  for (const auto &e : l.get()) { l.get() = std::filesystem::path("x"); n += (int)e.native().size(); }
  return n & 1;
}
