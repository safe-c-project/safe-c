// expect: a field holding a raw pointer, reference or view
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
struct H {
  int &r;
};
H f() {
  int a = 1;
  return H{a};
}
