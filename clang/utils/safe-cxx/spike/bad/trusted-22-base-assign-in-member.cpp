// expect: assigning a view through a reference
// A base class's assignment called on *this copies the argument's borrows
// into the object.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }
 protected:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
class __unsafe Sub : public Cursor {
 public:
  explicit Sub(const std::string& s) : Cursor(s) {}
  void Take(const Sub& o) { Cursor::operator=(o); }
};
int main() { std::string a(50,'a'); Sub c(a); { std::string b(50,'b'); Sub d(b); c.Take(d); } return c.Get(); }
