// expect: 'f' points into 'h', which a later call may move or free
// A checked member may return a reference to the object a std::unique_ptr
// field owns; a non-const call on the holder ends it (T10).
#include <memory>
class __unsafe Inner {
 public:
  virtual ~Inner() = default;
  virtual int Get() const { return 1; }
};
class __unsafe Holder {
 public:
  Holder() : inner_(std::make_unique<Inner>()) {}
  const Inner& First() { return *inner_; }
  void Clear() { inner_ = nullptr; }

 private:
  std::unique_ptr<Inner> inner_;
};
int main() {
  Holder h;
  const Inner& f = h.First();
  h.Clear();
  return f.Get();
}
