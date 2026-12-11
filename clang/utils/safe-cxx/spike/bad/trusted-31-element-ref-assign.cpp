// expect: assigning an __unsafe class object through a reference
// A local reference to an element cannot carry new borrows back to the
// container.
#include <string>
#include <utility>
#include <optional>
#include <vector>
#include <memory>
#include <array>
#include <tuple>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() { std::string a(50,'a'); std::vector<Cursor> v; v.push_back(Cursor(a)); { std::string s(50,'x'); Cursor& r = v[0]; r = Cursor(s); } return v[0].Get(); }
