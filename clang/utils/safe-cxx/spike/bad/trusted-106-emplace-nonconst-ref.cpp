// expect: local variable 'v' does not live long enough
// Built in place from an __unsafe object, the element may keep the argument's address (R3).
#include <cstdlib>
#include <string>
#include <vector>
#include <optional>
class __unsafe View {
  const std::string* p_;
 public:
  __unsafe explicit View(const std::string& s) : p_(&s) {}
  __unsafe char first() const { return p_->empty() ? 0 : (*p_)[0]; }
  __unsafe std::size_t size() const { return p_->size(); }
  __unsafe const char& at(std::size_t i) const { if (i >= p_->size()) std::abort(); return (*p_)[i]; }
  __unsafe void set(const std::string& s) { p_ = &s; }
};
class __unsafe Outer {
  View* in_;
 public:
  __unsafe explicit Outer(View& v) : in_(&v) {}
  __unsafe void retarget(const std::string& s) { in_->set(s); }
  __unsafe char first() const { return in_->first(); }
};
int main() { std::string a = "x"; std::optional<Outer> o; { View v(a); o.emplace(v); } return o->first(); }
