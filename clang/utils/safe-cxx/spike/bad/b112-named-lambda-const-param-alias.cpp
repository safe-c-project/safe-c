// expect: an argument that overlaps a mutable reference argument
#include <string>
#include <vector>
int g(std::vector<std::string> &v, const std::string &s) {
  auto f = [&] { return (int)s.size(); };
  v.clear();
  return f();
}
int main() {
  std::vector<std::string> vec{"abc"};
  return g(vec, vec[0]);
}
