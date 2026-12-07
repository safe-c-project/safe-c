// expect: an __unsafe class with a raw pointer field and its own destructor that does not declare its move constructor, move assignment
// A temporary of an __unsafe class is destroyed after the code that frees what it borrows (R4 B).
#include <string>
class __unsafe Tag { std::string* s_ = nullptr; public: __unsafe explicit Tag(std::string& s) : s_(&s) {} __unsafe Tag(const Tag& o) : s_(o.s_) {} __unsafe Tag& operator=(const Tag& o) { s_ = o.s_; return *this; } __unsafe ~Tag() { s_->append("0123456789abcdefghijklmnopqrstuvwxyz"); } };
int main() { const Tag& t = Tag(std::string("abc").append("")); (void)t; }
