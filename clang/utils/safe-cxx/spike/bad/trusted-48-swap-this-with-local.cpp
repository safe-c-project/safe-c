// expect: local variable 's' does not live long enough
// std::swap(*this, t) with a local built from a local: the object would
// borrow the local after the member returns.
#include <string>
#include <utility>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  void Scratch() {
    std::string s(50, 'x');
    Cursor t(s);
    std::swap(*this, t);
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
  c.Scratch();
  return c.Get();
}
