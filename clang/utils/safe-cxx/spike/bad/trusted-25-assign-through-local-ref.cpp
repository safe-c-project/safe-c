// expect: assigning an __unsafe class object through a reference
// Assigning through a local reference would give the borrows to the
// reference alone, not to the variable it names.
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
int main() { std::string a(50,'a'); Cursor c(a); { std::string s(50,'x'); Cursor& r = c; r = Cursor(s); } return c.Get(); }
