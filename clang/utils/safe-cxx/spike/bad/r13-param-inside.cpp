// expect: 'r' points into 'p', which a later call may move or free before 'r' is used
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
static const std::string_view &pick(const std::vector<std::string_view> &v) { return v[0]; }
static std::size_t go(std::vector<std::string_view> &p) { const std::string_view &r = pick(p); p.resize(9000); return r.size(); }
int main() { std::vector<std::string_view> v; v.push_back("abc"); std::printf("%zu\n", go(v)); }
