// expect: a field without a default value ('p')
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
struct P {
  int *p;
};
P f() {
  int a = 1;
  return P{&a};
}
