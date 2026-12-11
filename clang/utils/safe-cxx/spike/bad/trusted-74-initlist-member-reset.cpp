// expect: temporary object does not live long enough
// A braced list given to an __unsafe member lends its backing array.
#include <initializer_list>
class __unsafe L {
 public:
  L() = default;
  L(std::initializer_list<int> il) { Init(il); }
  void Reset(std::initializer_list<int> il) { Init(il); }
  int Get() const { return Peek(); }

 private:
  __unsafe void Init(std::initializer_list<int> il) { p_ = il.begin(); }
  __unsafe int Peek() const { return p_[1]; }
  const int* p_ = nullptr;
};
int main() {
  L l;
  l.Reset({1, 2, 3});
  return l.Get();
}
