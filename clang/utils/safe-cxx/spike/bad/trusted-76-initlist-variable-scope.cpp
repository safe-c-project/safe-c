// expect: temporary object does not live long enough
// A named list's backing array lives as long as the list variable.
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
  {
    std::initializer_list<int> il = {1, 2, 3};
    l.Reset(il);
  }
  return l.Get();
}
