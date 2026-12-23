// expect: the result of 'z.val' points into 'n', which a later call may move or free before the result of 'z.val' is use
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
static void wipe(Node &n) { n.kids = std::vector<Node>(); }
int main(int argc, char **) { Node n; n.kids.resize(3); Node &x = n; Node &z = x.kids[0]; Node &y = argc > 0 ? x : z; wipe(y); std::printf("%d\n", z.val); }
