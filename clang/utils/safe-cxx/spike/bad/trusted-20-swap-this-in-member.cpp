// expect: local variable 'd' does not live long enough
// A checked member that swaps *this with an argument gives the object that
// argument's borrows: the caller's object borrows what it passed.
#include <string>
#include <utility>
class __unsafe C2 {
 public:
  explicit C2(const std::string& s) { Init(s); }
  void Adopt(C2& o) { std::swap(*this, o); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() {
  std::string a(50, 'a');
  C2 c(a);
  { std::string b(50, 'b'); C2 d(b); c.Adopt(d); }
  return c.Get();
}
