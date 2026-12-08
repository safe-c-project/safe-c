// expect: a std::unique_ptr or std::vector field of __unsafe objects named through an object other than this
// A checked member may use its own std::vector field of trusted objects, but
// not another object's: the borrow checker follows this->v_ as a variable of
// its own, while a borrow given to o.v_ would not be recorded on o.
#include <vector>
class __unsafe View {
 public:
  explicit View(const int& x) { Set(x); }
  int Get() const { return Read(); }

 private:
  __unsafe void Set(const int& x) { p_ = &x; }
  __unsafe int Read() const { return *p_; }
  const int* p_ = nullptr;
};
class __unsafe Holder {
 public:
  void Fill(Holder& o) {
    int local = 3;
    o.v_.emplace_back(local);
  }
  int Sum() const {
    int s = 0;
    for (const View& v : v_) s += v.Get();
    return s;
  }

 private:
  std::vector<View> v_;
};
int main() {
  Holder a;
  Holder b;
  a.Fill(b);
  return b.Sum();
}
