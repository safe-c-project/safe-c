// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its move constructor, move assignment
// A container of __unsafe class objects runs their destructors, so it may
// not outlive what they borrow.
#include <string>
#include <vector>
class __unsafe App {
 public:
  explicit App(std::string& s) { Init(s); }
  App(const App&) = default;
  App& operator=(const App&) = default;
  ~App() { Flush(); }

 private:
  __unsafe void Init(std::string& s) { d_ = &s; }
  __unsafe void Flush() { n_ += d_->size(); }
  std::string* d_ = nullptr;
  size_t n_ = 0;
};
int main() {
  std::vector<App> v;
  {
    std::string s(50, 'x');
    v.push_back(App(s));
  }
  return 0;
}
