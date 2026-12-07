// expect: local variable 's' does not live long enough
// What a member gives *this must outlive the member: a local may not escape
// into the object (here through an __unsafe member that keeps a borrow).
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  void Reload() {
    std::string s(50, 'x');
    Init(s);
  }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() {
  std::string a(50, 'a');
  Cursor c(a);
  c.Reload();
  return c.Get();
}
