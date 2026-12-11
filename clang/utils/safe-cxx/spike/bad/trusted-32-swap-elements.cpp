// expect: local variable 's' does not live long enough
// std::swap of two elements gives each container the other's borrows.
#include <string>
#include <string_view>
#include <optional>
#include <vector>
#include <utility>
#include <algorithm>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }
 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() { std::string a(50,'a'); std::vector<Cursor> v; v.push_back(Cursor(a)); { std::string s(50,'x'); std::vector<Cursor> w; w.push_back(Cursor(s)); std::swap(v[0], w[0]); } return v[0].Get(); }
