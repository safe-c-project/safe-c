// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
static constexpr char L[] = "a long string that lives on the heap, not inline";
static int go(double x, std::vector<int> &v) { int &r = v[0]; if (x >= -5.0 || x > 2.0) return 0; v.resize(9000); return r; }
int main(int argc, char **) { std::vector<int> v(3, 1); std::printf("%d\n", go(argc * -100.0, v)); }
