// expect: dereferencing 'o', which may be null here
#include <memory>
#include <optional>
struct S {
  int x = 7;
};
int f() {
  std::optional<int> o;
  o.reset();
  return *o;
}
