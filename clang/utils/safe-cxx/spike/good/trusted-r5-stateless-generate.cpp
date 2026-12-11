// Round 5: a capture-less generator and a stateless functor have no state to lend.
#include <algorithm>
#include <vector>
class __unsafe IRef {
  const int* p_ = nullptr;
public:
  IRef() = default;
  __unsafe explicit IRef(const int& x) : p_(&x) {}
  __unsafe int Get() const { return p_ ? *p_ : -1; }
};
static const int k = 7;
int main() {
  std::vector<IRef> rs(1);
  std::ranges::generate(rs, [] { return IRef(k); });
  return rs[0].Get();
}
