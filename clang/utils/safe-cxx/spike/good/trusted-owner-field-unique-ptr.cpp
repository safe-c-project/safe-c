// A trusted class's checked member calls through its std::unique_ptr field of
// another trusted class, as it could through a local of that type (T4).
// From LevelDB's IteratorWrapper, which holds std::unique_ptr<Iterator>.
#include <memory>

class __unsafe Inner {
 public:
  virtual ~Inner() = default;
  virtual int Get() const = 0;
};

class __unsafe Holder {
 public:
  int Get() const { return inner_->Get(); }

 private:
  std::unique_ptr<Inner> inner_;
};
