// expect: stack memory associated with parameter 'it' is returned
// ++it hands back the by-value parameter itself, not an element of what it
// points into; the caller reads the dead iterator (stack-use-after-return).
#include <vector>
using It = std::vector<int>::const_iterator;
static const It &pi(It it) { return ++it; }
int main() {
  std::vector<int> v{1, 2, 3};
  const It &r = pi(v.begin());
  return *r;
}
