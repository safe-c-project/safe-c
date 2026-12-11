// expect: temporary object does not live long enough
// An initializer_list object (explicit, a by-value parameter, or built by the library) lends its backing array (round 3).
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <optional>
#include <vector>
class __unsafe IL {
  const int* p_ = nullptr; std::size_t n_ = 0;
public:
  IL() = default;
  __unsafe IL(std::initializer_list<int> l) : p_(l.begin()), n_(l.size()) {}
  __unsafe int at(std::size_t i) const { return i < n_ ? p_[i] : -1; }
};
IL mk(std::initializer_list<int> l) { return IL(l); }
int main(int argc, char**) { std::vector<IL> v; v.push_back(mk({argc, argc})); printf("%d\n", v[0].at(1)); }
