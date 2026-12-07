// expect: local variable 's' does not live long enough
// u->Reset(s) gives the object in u what s lends: u then borrows s. (A const
// operator-> is handed u through a cast, whose origins are not u's.)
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
int main() {
  std::string a(50, 'a');
  auto u = std::make_unique<Cursor>(a);
  {
    std::string s(50, 'x');
    u->Reset(s);
  }
  return u->Get();
}
