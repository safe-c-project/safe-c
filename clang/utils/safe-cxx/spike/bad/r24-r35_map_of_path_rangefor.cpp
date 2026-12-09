// expect: a range-for loop whose iterator holds a borrow inside a class
// Round 24: a range-for loop over std::filesystem::path while the body changes the path.
#include <filesystem>
#include <map>
#include <string>
int main() {
  std::map<int, std::filesystem::path> m;
  m[1] = std::filesystem::path(std::string(64, 'a') + "/" + std::string(64, 'b') + "/c");
  int n = 0;
  for (const auto &e : m.at(1)) { m.erase(1); n += (int)e.native().size(); if (n > 1000) break; }
  return n & 1;
}
