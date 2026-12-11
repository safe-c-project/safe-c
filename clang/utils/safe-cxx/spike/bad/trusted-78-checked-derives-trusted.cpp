// expect: a class derived from an __unsafe class
// A checked class may still not derive from an __unsafe one: it would reach
// the base's fields and be converted to it without the rules.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  const char* p_ = nullptr;
};
struct Plain : Cursor {
  using Cursor::Cursor;
};
int main() {
  std::string s(50, 'x');
  Plain p(s);
  return 0;
}
