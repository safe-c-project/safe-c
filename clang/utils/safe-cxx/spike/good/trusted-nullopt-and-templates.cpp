// o = std::nullopt while the borrow is alive ends it, as o.reset() does; a
// constructor given the variable itself (or a reference parameter) is fine;
// __unsafe on the first declaration of a template carries to its definition.
#include <memory>
#include <optional>
#include <string>
class __unsafe Tee {
 public:
  explicit Tee(std::string& s) { Init(s); }
  Tee(const Tee&) = default;
  Tee& operator=(const Tee&) = default;
  Tee(Tee&&) = default;
  Tee& operator=(Tee&&) = default;
  ~Tee() { Flush(); }

 private:
  __unsafe void Init(std::string& s) { a_ = &s; }
  __unsafe void Flush() { volatile char x = a_->data()[10]; (void)x; }
  std::string* a_ = nullptr;
};
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  void Reset(const std::string& s) { Init(s); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  const char* p_ = nullptr;
};
struct Setter {
  Setter(Cursor& c, const std::string& s) { c.Reset(s); }
  Setter(Cursor& c, const std::string& s, int) : Setter(c, s) {}
};
template <class T> __unsafe int f(T x);
template <class T> __unsafe int f(T x) { return (int)x; }
template <class T> class Box {
 public:
  __unsafe int g(T x);
};
template <class T> int Box<T>::g(T x) { return (int)x; }
int main() {
  std::string s(50, 'x');
  std::optional<Tee> o;  // declared after s: the drop check (T14)
  o.emplace(s);
  o = std::nullopt;
  s.append(1000, 'y');  // the borrow ended at nullopt
  std::string a(50, 'a'), b(50, 'b');
  Cursor c(a);
  Setter x(c, b, 1);
  auto u = std::make_unique<Cursor>(a);
  u->Reset(b);
  Box<int> box;
  return f(1) + box.g(1) - 2;
}
