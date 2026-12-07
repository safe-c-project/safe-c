// expect: an iterator that may not come from this container
#include <vector>
int main() {
  std::vector<int> v(10), w(10);
  v.insert(w.begin(), 3);
  return v[0];
}
