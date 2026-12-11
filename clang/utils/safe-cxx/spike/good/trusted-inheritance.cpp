// __unsafe classes deriving from __unsafe classes: inherited members, a
// Base& parameter, a virtual call through a base reference, a CRTP base and a
// dependent base all give the derived variable its borrows; while what it
// borrows outlives it, all of it compiles. So does a braced list used within
// its full-expression.
#include <initializer_list>
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  virtual ~Cursor() = default;
  void Reset(const std::string& s) { Init(s); }
  virtual char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
class __unsafe DCursor : public Cursor {
 public:
  using Cursor::Cursor;
  char Get() const override { return Cursor::Get(); }
};
void Fill(Cursor& c, const std::string& s) { c.Reset(s); }
char Read(const Cursor& c) { return c.Get(); }
template <class D> class __unsafe Counted {
 public:
  int Count() const { return n_; }

 private:
  int n_ = 0;
};
class __unsafe Node : public Counted<Node> {};
template <class B> class __unsafe Wrap : public B {
 public:
  using B::B;
};
class __unsafe L {
 public:
  L(std::initializer_list<int> il) { Init(il); }
  int Get() const { return Peek(); }

 private:
  __unsafe void Init(std::initializer_list<int> il) { p_ = il.begin(); }
  __unsafe int Peek() const { return p_[1]; }
  const int* p_ = nullptr;
};
int main() {
  std::string a(50, 'a');
  std::string s(50, 'x');
  std::string t(50, 't');
  std::string u(50, 'u');
  std::string v(50, 'v');
  DCursor d(a);
  d.Reset(s);
  Fill(d, t);
  int r = Read(d) + d.Get();
  Wrap<Cursor> w(u);
  w.Reset(v); // not u: w may hold a mutable borrow of u (T13)
  r += w.Get();
  Node n;
  r += n.Count();
  return r + L{1, 2, 3}.Get();
}
