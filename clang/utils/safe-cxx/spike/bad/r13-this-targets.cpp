// expect: this call may change or free memory that a borrow still in use points into; the borrow would dangle after it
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
struct [[gsl::Pointer]] Cur { Node &n_; explicit Cur(Node &n) : n_(n) {} Node &top() const { return n_; } int go() const { Node &a = top(); Node &k = a.kids[0]; a.kids = std::vector<Node>(); return k.val; } };
int main() { Node n; n.kids.resize(3); Cur c(n); std::printf("%d\n", c.go()); }
