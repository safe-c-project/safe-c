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
struct Node { std::vector<int> k = {1, 2, 3}; void wipe() { k = std::vector<int>(); } };
static int go(const std::vector<std::unique_ptr<Node>> &u, const int &r) { std::for_each(u.begin(), u.end(), &Node::wipe); return r; }
int main() { std::vector<std::unique_ptr<Node>> v; v.push_back(std::make_unique<Node>()); std::printf("%d\n", go(v, v[0]->k[0])); }
