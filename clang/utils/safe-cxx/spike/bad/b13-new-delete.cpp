// expect: allocated object does not live long enough
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int f() {
  int *p = new int(1);
  delete p;
  return *p;
}
