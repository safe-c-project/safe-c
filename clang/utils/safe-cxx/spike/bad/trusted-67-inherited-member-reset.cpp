// expect: a variable whose destructor may read what it borrows, holding a borrow of a variable declared after it
// An inherited member given a borrow through the derived variable gives it
// to that variable.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  virtual ~Cursor() = default;
  void Reset(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
class __unsafe DCursor : public Cursor {
 public:
  using Cursor::Cursor;
};
int main() {
  std::string a(50, 'a');
  DCursor d(a);
  {
    std::string s(50, 'x');
    d.Reset(s);
  }
  return d.Get();
}
