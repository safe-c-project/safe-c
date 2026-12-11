// expect: a range-for loop whose iterator holds a borrow inside a class
// Round 24: a range-for loop over std::filesystem::path while the body changes the path.
#include <filesystem>
#include <string>
static int walk(std::filesystem::path &p) {
  int n = 0;
  for (const auto &e : p) { p = std::filesystem::path("x"); n += (int)e.native().size(); }
  return n;
}
int main() {
  std::filesystem::path p(std::string(64, 'a') + "/" + std::string(64, 'b') + "/c");
  return walk(p) & 1;
}
