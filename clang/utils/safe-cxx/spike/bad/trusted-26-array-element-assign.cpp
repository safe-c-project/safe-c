// expect: local variable 's' does not live long enough
// Assigning an element of a std::array adds the new borrows to the array.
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
int main() { std::string a(50,'a'); std::array<Cursor,1> arr{Cursor(a)}; { std::string s(50,'x'); arr[0] = Cursor(s); } return arr[0].Get(); }
