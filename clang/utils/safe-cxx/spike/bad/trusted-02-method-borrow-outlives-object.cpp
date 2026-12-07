// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its move constructor, move assignment
// A reference returned by an __unsafe class's method borrows the object.
#include <string>
#include <string_view>
class __unsafe Box {
 public:
  Box() { Alloc(); }
  Box(const Box&) = delete;
  Box& operator=(const Box&) = delete;
  ~Box() { Free(); }
  const std::string& Get() const { return Ref(); }

 private:
  __unsafe void Alloc() { s_ = new std::string(50, 'x'); }
  __unsafe void Free() { delete s_; }
  __unsafe const std::string& Ref() const { return *s_; }
  std::string* s_ = nullptr;
};
int main() {
  std::string_view v = "";
  {
    Box b;
    v = b.Get();
  }
  return v[0];
}
