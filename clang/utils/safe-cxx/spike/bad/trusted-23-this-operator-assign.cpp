// expect: assigning a view through a reference
// this->operator=(o) in a member copies o's borrows into the caller's object.
#include <string>
class __unsafe C2 {
 public:
  explicit C2(const std::string& s) { Init(s); }
  void Take(const C2& o) { this->operator=(o); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() { std::string a(50,'a'); C2 c(a); { std::string b(50,'b'); C2 d(b); c.Take(d); } return c.Get(); }
