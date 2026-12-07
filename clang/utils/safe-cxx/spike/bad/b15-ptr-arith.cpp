// expect: pointer arithmetic
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int f(int *p) { return *(p + 4); }
