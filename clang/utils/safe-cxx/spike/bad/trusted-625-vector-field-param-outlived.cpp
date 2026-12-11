// expect: local variable 'x' does not live long enough
// A checked member that stores a borrow of its argument in a std::vector
// field of trusted objects makes the holder borrow that argument (T11): the
// holder may not be used after the argument dies.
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
  void Add(const int& x) { v_.emplace_back(x); }
  int Sum() const {
    int s = 0;
    for (const View& v : v_) s += v.Get();
    return s;
  }

 private:
  std::vector<View> v_;
};
int main() {
  Holder h;
  {
    int x = 3;
    h.Add(x);
  }
  return h.Sum();
}
