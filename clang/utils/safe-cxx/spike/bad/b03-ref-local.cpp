// expect: stack memory associated with local variable 'a' is returned
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int &f() {
  int a = 1;
  int &r = a;
  return r;
}
