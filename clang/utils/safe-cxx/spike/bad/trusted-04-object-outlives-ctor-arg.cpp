// expect: local variable 's' does not live long enough
// An __unsafe class object borrows what its constructor was given.
#include <memory>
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
  std::unique_ptr<Cursor> c;
  {
    std::string s(50, 'x');
    c = std::make_unique<Cursor>(s);
  }
  return c->Get();
}
