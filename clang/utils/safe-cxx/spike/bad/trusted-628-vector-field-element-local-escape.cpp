// expect: stack memory associated with local variable 'local' escapes to the field 'v_'
// A non-const call on an element of a std::vector field of trusted objects
// may give the element a borrow; a local's dies when the member returns.
#include <vector>
class __unsafe View {
 public:
  explicit View(const int& x) { Set(x); }
  void Reset(const int& x) { Set(x); }
  int Get() const { return Read(); }

 private:
  __unsafe void Set(const int& x) { p_ = &x; }
  __unsafe int Read() const { return *p_; }
  const int* p_ = nullptr;
};
class __unsafe Holder {
 public:
  explicit Holder(const int& x) { v_.emplace_back(x); }
  void Repoint() {
    int local = 4;
    v_[0].Reset(local);
  }
  int Get() const { return v_[0].Get(); }

 private:
  std::vector<View> v_;
};
int main() {
  int x = 3;
  Holder h(x);
  h.Repoint();
  return h.Get();
}
