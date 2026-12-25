// std::dynamic_pointer_cast checks the dynamic type, gives an empty
// shared_ptr on a mismatch, keeps const and shares the control block (#175).
// run:
#include <memory>

struct Base {
  virtual ~Base() = default;
};

struct Derived : Base {
  int value = 7;
};

struct Other : Base {};

std::shared_ptr<const Derived> _Nullable try_downcast(std::shared_ptr<const Base> base) {
  return std::dynamic_pointer_cast<const Derived>(base);
}

int main() {
  std::shared_ptr<const Base> d = std::make_shared<const Derived>();
  std::shared_ptr<const Base> o = std::make_shared<const Other>();
  std::shared_ptr<const Derived> hit = try_downcast(d);
  std::shared_ptr<const Derived> miss = try_downcast(o);
  return hit && hit->value == 7 && !miss && d.use_count() == 2 ? 0 : 1;
}
