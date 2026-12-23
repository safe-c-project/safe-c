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
struct B { [[noreturn]] virtual void die() const { throw 1; } virtual ~B() = default; };
struct D : B { void die() const override {} };
static int go(const B &b, std::vector<int> &v) { int &r = v[0]; b.die(); v.resize(9000); return r; }
int main() { D d; std::vector<int> v(3, 1); std::printf("%d\n", go(d, v)); }
