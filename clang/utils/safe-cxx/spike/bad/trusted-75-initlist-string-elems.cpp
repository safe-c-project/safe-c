// expect: temporary object does not live long enough
// The elements of a braced list's backing array die with it.
#include <initializer_list>
#include <string>
class __unsafe L {
 public:
  explicit L(std::initializer_list<std::string> il) { Init(il); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(std::initializer_list<std::string> il) {
    p_ = il.begin()->data();
  }
  __unsafe char Peek() const { return p_[10]; }
  const char* p_ = nullptr;
};
int main() {
  L l{std::string(50, 'x')};
  return l.Get();
}
