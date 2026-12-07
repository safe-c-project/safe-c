// expect: giving an __unsafe class object borrows through a reference
// The same through the constructor of an __unsafe class, and a temporary
// string that dies at the end of the statement.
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
class __unsafe Setter {
 public:
  Setter(Cursor& c, const std::string& s) { c.Reset(s); }
};
int main() {
  std::string a(50, 'a');
  Cursor c(a);
  Cursor& r = c;
  Setter x(r, std::string(50, 'x'));
  return c.Get();
}
