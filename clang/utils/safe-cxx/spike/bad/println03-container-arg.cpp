// expect: an argument that overlaps a mutable reference argument
// Only scalars, strings and views count as read-only format arguments; a
// vector and a reference into it still may not be passed together.
#include <print>
#include <vector>

int main() {
  std::vector<int> v{1, 2};
  int &r = v[0];
  std::println("{} {}", v, r);
}
