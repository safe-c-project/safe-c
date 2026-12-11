// expect: 'v' points into 't', which a later call may move or free before 'v' is used
#include <string>
#include <string_view>
#include <cstdio>
class Text {
  std::string s_ = std::string(100, 'a');
 public:
  auto begin() const { return s_.begin(); }
  auto end() const { return s_.end(); }
  void grow() { s_.append(1000, 'b'); }
};
int main() {
  Text t;
  std::string_view v(t);
  t.grow();
  std::printf("%c\n", v[0]);
}
