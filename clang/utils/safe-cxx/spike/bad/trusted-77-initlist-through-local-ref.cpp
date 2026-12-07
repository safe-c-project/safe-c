// expect: giving an __unsafe class object borrows through a reference
// A braced list is a borrow: it may not be given through a local reference.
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
  L& r = l;
  r.Reset({1, 2, 3});
  return l.Get();
}
