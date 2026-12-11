// expect: giving an __unsafe class object borrows through a reference
// A reference bound to *o is not o: a constructor given it is refused.
#include <optional>
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  void Reset(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
struct Setter {
  Setter(Cursor& c, const std::string& s) { c.Reset(s); }
};
int main() {
  std::string a(50, 'a');
  std::optional<Cursor> o(std::in_place, a);
  Cursor& r = *o;
  {
    std::string s(50, 'x');
    Setter x(r, s);
  }
  return o->Get();
}
