// expect: local variable 'd' does not live long enough
// Passing *this to a function taking a non-const reference gives the object
// what the member's arguments lend.
#include <string>
#include <utility>
class __unsafe C2 {
 public:
  explicit C2(const std::string& s) { Init(s); }
  void Adopt(C2& o);
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
void swapper(C2& x, C2& y) { std::swap(x, y); }
void C2::Adopt(C2& o) { swapper(*this, o); }
int main() {
  std::string a(50, 'a');
  C2 c(a);
  { std::string b(50, 'b'); C2 d(b); c.Adopt(d); }
  return c.Get();
}
