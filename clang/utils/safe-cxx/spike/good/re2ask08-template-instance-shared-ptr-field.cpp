// Ask 08: a class template instance with a field
// std::vector<std::shared_ptr<const Node>> is refused ("a variable whose type
// holds a borrow inside a class", "a temporary of a class that holds a
// borrow") when Node owns, through a unique_ptr, a class with a std::set
// member. The same field in a plain class (H1) is accepted, and so is the
// template when Node holds the std::set directly or when the field is a
// std::vector<Node>. Nothing here holds a borrow. Expected: h3 accepted like
// h1. Standalone (round 3's repro needed re2/regexp.h).
#include <memory>
#include <set>
#include <vector>
struct Builder {
  std::set<int> s;
};
struct Node {
  std::unique_ptr<Builder> b;
};
struct H1 {
  std::vector<std::shared_ptr<const Node>> v;
};
template <typename T> struct G {
  std::vector<std::shared_ptr<const Node>> v;
};
struct H3 {
  G<int> g;
};
int h1() {
  H1 a;
  return 0;
}
int h3() {
  H3 a;
  return 0;
} // refused
