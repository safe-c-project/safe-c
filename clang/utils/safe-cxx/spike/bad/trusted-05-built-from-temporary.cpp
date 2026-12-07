// expect: temporary object does not live long enough
// An __unsafe class object built from a temporary outlives it.
#include <string>
class __unsafe Cursor {
 public:
  explicit Cursor(const std::string& s) { Init(s); }
  char Get() const { return Peek(); }

 private:
  __unsafe void Init(const std::string& s) { p_ = s.data(); }
  __unsafe char Peek() const { return *p_; }
  const char* p_ = nullptr;
};
int main() {
  Cursor c(std::string(50, 'x'));
  return c.Get();
}
