// expect: reinterpret_cast
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
long f(double d) { return *reinterpret_cast<long *>(&d); }
