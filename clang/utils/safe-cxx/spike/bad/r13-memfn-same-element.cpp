// expect: a pointer to a member function that can write, handed to a library function is not allowed in Safe C++; pass a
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
struct Node { std::vector<int> k = {1, 2, 3}; bool eq(const Node &o) { const int &q = o.k[0]; k = std::vector<int>(); return q == 1; } };
int main() { std::vector<Node> v(2); std::printf("%d\n", std::equal(v.begin(), v.end(), v.begin(), v.end(), &Node::eq)); }
