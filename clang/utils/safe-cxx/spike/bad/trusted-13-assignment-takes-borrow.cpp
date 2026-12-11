// expect: local variable 's2' does not live long enough
// Assigning one __unsafe class object to another gives it the other's
// borrows.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return *p_; }
  const char* p_ = nullptr;
};
int main() {
  std::string s1(50, 'x');
  Cursor a(s1);
  {
    std::string s2(50, 'y');
    Cursor b(s2);
    a = b;
  }
  return a.Get();
}
