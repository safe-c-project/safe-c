// Round 5: a vector of an __unsafe class with no destructor, declared before what it borrows, runs no code that reads the borrow.
#include <vector>
class __unsafe IRef {
  const int* p_ = nullptr;
public:
  __unsafe void Set(const int& x) { p_ = &x; }
  __unsafe int Get() const { return p_ ? *p_ : -1; }
};
int main() {
  std::vector<IRef> rs(1);
  int x = 5;
  rs[0].Set(x);
  return rs[0].Get();
}
