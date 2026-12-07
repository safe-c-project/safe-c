// expect: giving an __unsafe class object borrows through a reference
// A non-const member call may give the object what its arguments lend: it
// must be called on the variable, not through a local reference.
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
int main() {
  std::string a(50, 'a');
  Cursor c(a);
  {
    std::string s(50, 'x');
    Cursor& r = c;
    r.Reset(s);
  }
  return c.Get();
}
