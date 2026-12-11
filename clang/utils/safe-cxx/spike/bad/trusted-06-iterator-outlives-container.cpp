// expect: temporary object does not live long enough
// An iterator-like object a method returns borrows the object it came from.
#include <vector>
class __unsafe Iter {
 public:
  int Get() const { return Read(); }

 private:
  friend class List;
  __unsafe explicit Iter(const int* p) : p_(p) {}
  __unsafe int Read() const { return *p_; }
  const int* p_ = nullptr;
};
class __unsafe List {
 public:
  List() : v_(16, 7) {}
  Iter Begin() const { return First(); }

 private:
  __unsafe Iter First() const { return Iter(v_.data()); }
  std::vector<int> v_;
};
int main() {
  Iter it = List().Begin();
  return it.Get();
}
