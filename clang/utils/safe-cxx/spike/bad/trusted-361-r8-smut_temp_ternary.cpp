// expect: 'sv' points into 's', which a later call may move or free before 'sv' is used
// Round 8: an implicit destructor call of an __unsafe class (scope end, temporary, jump, unwind or holder) may change what it borrows.
#include <string>
#include <vector>
#include <optional>
#include <array>
#include <memory>
#include <utility>
// Ref: a trusted non-owning view of a std::string.
class __unsafe Ref {
  const std::string* p_;
public:
  __unsafe Ref(const std::string& s) : p_(&s) {}
  __unsafe Ref(const Ref& o) : p_(o.p_) {}
  __unsafe Ref& operator=(const Ref& o) { p_ = o.p_; return *this; }
  __unsafe void set(const std::string& s) { p_ = &s; }
  __unsafe char at0() const { return (*p_)[0]; }
  __unsafe std::size_t size() const { return p_->size(); }
};
// Mut: trusted class that borrows a vector mutably; its destructor frees the buffer (allowed by T14).
class __unsafe Mut {
  std::vector<int>* v_;
public:
  __unsafe explicit Mut(std::vector<int>& v) : v_(&v) {}
  Mut(const Mut&) = delete; Mut& operator=(const Mut&) = delete;
  Mut(Mut&&) = delete; Mut& operator=(Mut&&) = delete;
  __unsafe ~Mut() { v_->clear(); v_->shrink_to_fit(); }
  bool ok() const { return true; }
};
// IntRef: trusted read-only view of a vector's first element.
class __unsafe IntRef {
  const int* p_;
public:
  __unsafe explicit IntRef(const std::vector<int>& v) : p_(&v[0]) {}
  __unsafe IntRef(const IntRef& o) : p_(o.p_) {}
  __unsafe IntRef& operator=(const IntRef& o) { p_ = o.p_; return *this; }
  __unsafe int get() const { return *p_; }
};
inline void thrower(int n) { if (n > 0) throw n; }
#include <string_view>
class __unsafe SMut { std::string* s_; public: __unsafe explicit SMut(std::string& s) : s_(&s) {}
  SMut(const SMut&) = delete; SMut& operator=(const SMut&) = delete; SMut(SMut&&) = delete; SMut& operator=(SMut&&) = delete;
  __unsafe ~SMut() { s_->clear(); s_->shrink_to_fit(); } bool ok() const { return true; } };
int main(int argc, char**) { std::string s(40,'x'); std::string_view sv = SMut(s).ok() ? std::string_view(s) : std::string_view("a"); return sv[0]; }
