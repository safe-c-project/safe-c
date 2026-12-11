// expect: assigning an __unsafe class object through a reference
// A reference taken from o.value() is a local reference: assigning through it
// is refused.
#include <string>
#include <map>
#include <vector>
#include <optional>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() { std::string a(50,'a'); std::optional<Cursor> o(Cursor{a}); { std::string s(50,'x'); Cursor& r = o.value(); r = Cursor(s); } return o->Get(); }
