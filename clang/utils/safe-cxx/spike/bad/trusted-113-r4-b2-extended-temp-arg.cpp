// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its copy assignment, move constructor, move assignment
// A temporary of an __unsafe class is destroyed after the code that frees what it borrows (R4 B).
#include <string>
#include <cstddef>
class __unsafe Tag {
  std::string* s_ = nullptr;
public:
  __unsafe explicit Tag(std::string& s) : s_(&s) {}
  __unsafe Tag(const Tag& o) : s_(o.s_) {}
  __unsafe ~Tag() { volatile std::size_t n = s_->size(); (void)n; }
};
int main() { const Tag& t = Tag(std::string("abc").append("")); (void)t; }
