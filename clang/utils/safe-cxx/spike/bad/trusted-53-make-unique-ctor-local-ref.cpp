// expect: giving an __unsafe class object borrows through a reference
// make_unique forwards a local reference to a constructor taking Cursor&.
#include <memory>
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
    auto p = std::make_unique<Setter>(r, s);
  }
  return c.Get();
}
