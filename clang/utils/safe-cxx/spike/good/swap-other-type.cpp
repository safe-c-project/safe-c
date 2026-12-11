// A swap that takes another type by non-const reference cannot be handed one
// object twice: the library only swaps two objects of one type.
#include <vector>
class Binary {
  std::vector<unsigned char> m;

public:
  void swap(std::vector<unsigned char>& r) { m.swap(r); }
  std::size_t size() const { return m.size(); }
};
struct Counter {
  int n = 0;
};
struct Log {
  std::vector<int> v;
};
void swap(Counter& c, Log& l) {
  l.v.push_back(c.n);
  c.n = (int)l.v.size();
}
int main() {
  Binary b;
  std::vector<unsigned char> v{1, 2};
  b.swap(v);
  Counter c;
  Log l;
  swap(c, l);
  return (int)b.size() + c.n - 3;
}
