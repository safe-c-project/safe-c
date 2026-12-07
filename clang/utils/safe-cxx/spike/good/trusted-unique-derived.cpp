// unique_ptr<Base> from unique_ptr<Derived> moves the pointer: the base pointer borrows what the derived object
// borrows, not the moved-from temporary.
#include <cstdio>
#include <memory>
#include <string>
class __unsafe Base { public: virtual ~Base() = default; virtual char get() const { return 0; } };
class __unsafe Plain : public Base { public: char get() const override { return 1; } };
class __unsafe View : public Base {
  const char* p_;
public:
  __unsafe explicit View(const std::string& s) : p_(s.data()) {}
  __unsafe char get() const override { return p_[0]; }
};
int main() {
  std::unique_ptr<Base> a = std::make_unique<Plain>();
  std::string s(4, 'x');
  std::unique_ptr<Base> b = std::make_unique<View>(s);
  printf("%d %d\n", a->get(), b->get());
}
