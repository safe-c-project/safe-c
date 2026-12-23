// expect: this iterator may not come from the container the call works on; the call could walk past that container's end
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
struct Node { std::vector<Node> kids; int val = 7; };
int main() { std::vector<Node> v(2); v[0].kids.resize(3); v.insert(v[0].kids.begin(), Node{}); std::printf("%zu\n", v.size()); }
