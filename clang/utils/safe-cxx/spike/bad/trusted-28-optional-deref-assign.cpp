// expect: local variable 's' does not live long enough
// Assigning *o adds the new borrows to the optional.
#include <string>
#include <optional>
#include <vector>
#include <deque>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() { std::string a(50,'a'); std::optional<Cursor> o(Cursor{a}); { std::string s(50,'x'); *o = Cursor(s); } return o->Get(); }
