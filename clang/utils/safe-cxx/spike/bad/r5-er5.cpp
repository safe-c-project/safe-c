// expect: an argument that overlaps a mutable reference argument
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string> vs{std::string(100, 'a'), std::string(100, 'b'),
                              std::string(100, 'c')};
  std::string_view s0(vs[0]);
  std::string_view sv = s0.substr(0);
  int n = 0;
  std::erase_if(vs, [sv, &n](const std::string &s) {
    n += sv[50];
    return s[0] == 'a';
  });
  return n & 1;
}
