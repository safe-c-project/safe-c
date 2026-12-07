// expect: local variable 'n' does not live long enough
// Built in place from an __unsafe object, the element may keep the argument's address (R3).
#include <cstdlib>
#include <string>
#include <vector>
#include <optional>
class __unsafe Name {
  const std::string* p_;
 public:
  __unsafe explicit Name(const std::string& s) : p_(&s) {}
  __unsafe char first() const { return (*p_)[0]; }
};
class __unsafe NameRef {
  const Name* n_;
 public:
  __unsafe explicit NameRef(const Name& n) : n_(&n) {}
  __unsafe char first() const { return n_->first(); }
};
int main() {
  std::string s = "x";
  std::optional<NameRef> o;
  { Name n(s); o.emplace(n); }
  return o->first();
}
