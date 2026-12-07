// New borrows given to an __unsafe class object through its variable, its
// container's variable or a reference parameter, from sources that outlive it.
#include <optional>
#include <string>
#include <utility>
#include <vector>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  void Reset(const std::string& s) { Init(s); }
  void Adopt(Cursor& o) { std::swap(*this, o); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[0]; }
  const char* p_ = nullptr;
};
void Retarget(Cursor& c, const std::string& s) { c.Reset(s); }
int main() {
  std::string a(50, 'a'), b(50, 'b');
  int n = 0;
  { Cursor c(a); c.Reset(b); n += c.Get(); }
  { Cursor c(a); Cursor d(b); c.Adopt(d); n += c.Get(); }
  { Cursor c(a); Retarget(c, b); n += c.Get(); }
  { std::vector<Cursor> v; v.push_back(Cursor(a)); v[0] = Cursor(b); n += v[0].Get(); }
  { std::vector<Cursor> v; v.push_back(Cursor(a)); v.front().Reset(b); n += v[0].Get(); }
  { std::optional<Cursor> o(Cursor{a}); *o = Cursor(b); n += o->Get(); }
  { std::optional<Cursor> o(Cursor{a}); o->Reset(b); n += o->Get(); }
  return n > 0 ? 0 : 1;
}
