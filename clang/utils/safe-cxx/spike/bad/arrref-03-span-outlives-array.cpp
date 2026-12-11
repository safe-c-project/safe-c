// expect: stack memory associated with local variable 'a' is returned
// A span over a local array may not outlive the array.
#include <span>
std::span<const int> keep() {
  const int a[4] = {1, 2, 3, 4};
  return std::span(a);
}
int main() { return keep()[2]; }
