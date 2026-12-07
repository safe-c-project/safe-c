// expect: local variable 's' does not live long enough
// Assigning v.front() adds the new borrows to the vector.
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
int main() { std::string a(50,'a'); std::vector<Cursor> v; v.push_back(Cursor(a)); { std::string s(50,'x'); v.front() = Cursor(s); } return v[0].Get(); }
