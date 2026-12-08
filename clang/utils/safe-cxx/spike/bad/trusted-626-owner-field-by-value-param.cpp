// expect: stack memory associated with parameter 'x' escapes to the field 'v_'
// A checked member may not give the object in a std::unique_ptr field a
// borrow of its by-value parameter, which dies when the member returns.
#include <memory>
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
  void Take(int x) { v_ = std::make_unique<View>(x); }
  int Get() const { return v_ ? v_->Get() : 0; }

 private:
  std::unique_ptr<View> v_;
};
int main() {
  Holder h;
  h.Take(3);
  return h.Get();
}
