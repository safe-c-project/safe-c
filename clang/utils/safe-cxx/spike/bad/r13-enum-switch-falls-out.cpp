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
enum class E { A, B };
static int go(E e, std::vector<int> &v) { int &r = v[0]; switch (e) { case E::A: return 1; case E::B: return 2; } v.resize(9000); return r; }
int main(int argc, char **) { std::vector<int> v(3, 1); std::printf("%d\n", go(static_cast<E>(argc + 5), v)); }
