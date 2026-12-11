// expect: an argument that overlaps a mutable reference argument is not allowed in Safe C++
// One thread gets the struct, the other a field of it.
#include <safe/join.hpp>
#include <vector>
struct P { std::vector<int> v; std::vector<int> w; };
int main() {
  P p;
  safe::join([](P &q) { q.v.clear(); }, p, [](std::vector<int> &v) { v.push_back(1); }, p.v);
}
