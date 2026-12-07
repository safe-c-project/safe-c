// expect: temporary object does not live long enough
// An initializer_list object lends its backing array (round 3 minimal).
#include <initializer_list>
#include <optional>
#include <cstdio>
class __unsafe IL {
  const int* p_ = nullptr;
public:
  __unsafe IL(std::initializer_list<int> l) : p_(l.begin()) {}
  __unsafe int get() const { return *p_; }
};
int main(int argc, char**) { IL f(std::initializer_list<int>{argc}); printf("%d\n", f.get()); }
