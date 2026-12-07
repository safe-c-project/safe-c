// expect: local variable 't' does not live long enough
// An __unsafe class object passed by non-const reference may come back
// borrowing anything the call could lend.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return *p_; }
  const char* p_ = nullptr;
};
class __unsafe Table {
 public:
  Table() : data_(50, 'y') {}
  void Reseat(Cursor& c) const { Seat(c); }

 private:
  __unsafe void Seat(Cursor& c) const { c = Cursor(data_); }
  std::string data_;
};
int main() {
  std::string s(50, 'x');
  Cursor c(s);
  {
    Table t;
    t.Reseat(c);
  }
  return c.Get();
}
