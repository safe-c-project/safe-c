// expect: stack memory associated with local variable 'x' escapes to the field 'r_'
// A checked member of an __unsafe class may use its std::unique_ptr field of
// trusted objects, but may not give the object it owns a borrow of a local:
// the local dies when the member returns, and the object reads it later.
#include <memory>
class __unsafe Ref {
 public:
  explicit Ref(int& x) { Set(x); }
  Ref(const Ref&) = delete;
  Ref& operator=(const Ref&) = delete;
  Ref(Ref&&) = delete;
  Ref& operator=(Ref&&) = delete;
  ~Ref() = default;
  int Get() const { return Read(); }

 private:
  __unsafe void Set(int& x) { p_ = &x; }
  __unsafe int Read() const { return *p_; }
  int* p_ = nullptr;
};
class __unsafe Holder {
 public:
  void Fill() {
    int x = 3;
    r_ = std::make_unique<Ref>(x);
  }
  int Get() const { return r_ ? r_->Get() : 0; }

 private:
  std::unique_ptr<Ref> r_;
};
int main() {
  Holder h;
  h.Fill();
  return h.Get();
}
