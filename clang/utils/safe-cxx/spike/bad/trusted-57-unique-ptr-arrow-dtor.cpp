// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its copy constructor, copy assignment, move constructor, move assignment
// The destructor of an __unsafe class may read what it borrows: u's
// destructor runs after s is gone.
#include <memory>
#include <string>
class __unsafe Tee {
 public:
  explicit Tee(std::string& s) { Init(s); }
  void Retarget(std::string& s) { Init(s); }
  ~Tee() { Flush(); }

 private:
  __unsafe void Init(std::string& s) { a_ = &s; }
  __unsafe void Flush() { volatile char x = a_->data()[10]; (void)x; }
  std::string* a_ = nullptr;
};
int main() {
  std::string a(50, 'a');
  auto u = std::make_unique<Tee>(a);
  {
    std::string s(50, 'x');
    u->Retarget(s);
  }
  return 0;
}
