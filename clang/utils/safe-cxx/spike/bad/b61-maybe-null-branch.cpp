// expect: dereferencing 'p', which may be null here
#include <memory>
#include <optional>
struct S {
  int x = 7;
};
int f(bool b) {
  auto p = std::make_unique<int>(1);
  if (b)
    p = nullptr;
  return *p;
}
