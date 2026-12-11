// expect: a field holding a raw pointer, reference or view
// A reference to a std::array as a field: refused like any stored borrow (the
// compiler used to crash here, checking whether the field needs a default).
#include <array>
struct R {
  const std::array<int, 3> &value;
};
int main() {
  std::array<int, 3> a{1, 2, 3};
  R r{a};
  return r.value[0];
}
