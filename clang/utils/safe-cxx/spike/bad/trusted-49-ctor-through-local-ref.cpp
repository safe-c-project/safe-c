// expect: giving an __unsafe class object borrows through a reference
// A constructor taking Cursor& may give it what its other arguments lend, as
// a function does: it must be given the variable, not a local reference.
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
  Cursor c(a);
  Cursor& r = c;
  {
    std::string s(50, 'x');
    Setter x(r, s);
  }
  return c.Get();
}
