// expect: dereferencing 'p', which may be null here
#include <memory>
#include <optional>
struct S {
  int x = 7;
};
int f() {
  std::unique_ptr<int> p;
  return *p;
}
