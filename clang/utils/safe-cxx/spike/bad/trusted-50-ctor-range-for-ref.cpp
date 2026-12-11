// expect: giving an __unsafe class object borrows through a reference
// A braced temporary built from a range-for reference: the borrows would go
// to the reference, not the vector.
#include <vector>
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
struct Setter {
  Setter(Cursor& c, const std::string& s) { c.Reset(s); }
};
int main() {
  std::string a(50, 'a');
  std::vector<Cursor> v;
  v.emplace_back(a);
  {
    std::string s(50, 'x');
    for (Cursor& e : v) Setter{e, s};
  }
  return v[0].Get();
}
