// expect: a base of an __unsafe class that is not __unsafe
// An __unsafe class may not derive from a checked struct: its public fields
// would be reached from outside, under the class's __unsafe code.
#include <vector>
struct Data {
  std::vector<int> v;
};
class __unsafe Holder : public Data {
 public:
  Holder() { v.assign(10, 1); Init(); }
  int Get() const { return Peek(); }

 private:
  __unsafe void Init() { p_ = v.data(); }
  __unsafe int Peek() const { return p_[5]; }
  const int* p_ = nullptr;
};
int main() {
  Holder h;
  h.v.resize(10000);
  return h.Get();
}
