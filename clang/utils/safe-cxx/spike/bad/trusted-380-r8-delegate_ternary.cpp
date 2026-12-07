// expect: temporary object does not live long enough
// Round 8: a base or delegating constructor initializer keeps a borrow of a by-value parameter or temporary.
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
#include <span>
// Mut2: movable Mut; moved-from object does nothing on destruction.
class __unsafe Mut2 { std::vector<int>* v_; public:
  __unsafe explicit Mut2(std::vector<int>& v) : v_(&v) {}
  Mut2(const Mut2&) = delete; Mut2& operator=(const Mut2&) = delete;
  __unsafe Mut2(Mut2&& o) : v_(o.v_) { o.v_ = nullptr; }
  __unsafe Mut2& operator=(Mut2&& o) { if (v_) { v_->clear(); v_->shrink_to_fit(); } v_ = o.v_; o.v_ = nullptr; return *this; }
  __unsafe ~Mut2() { if (v_) { v_->clear(); v_->shrink_to_fit(); } } };
// Appender: borrows a vector mutably; add2 grows it before reading x (x must not point into the vector: T13).
class __unsafe Appender { std::vector<int>* v_; public:
  __unsafe explicit Appender(std::vector<int>& v) : v_(&v) {}
  __unsafe Appender(const Appender& o) : v_(o.v_) {}
  Appender& operator=(const Appender&) = delete;
  __unsafe void add2(const int& x) { v_->reserve(v_->capacity() * 4 + 64); v_->push_back(x); }
  __unsafe int first() const { return (*v_)[0]; } };
template<class T> class __unsafe Box { T* p_; public:
  __unsafe explicit Box(T& t) : p_(&t) {}
  __unsafe Box(const Box& o) : p_(o.p_) {}
  Box& operator=(const Box&) = delete;
  __unsafe T& get() const [[clang::lifetimebound]] { return *p_; } };
#include <deque>
// Watch: reads what it borrows in its destructor (allowed by T14).
class __unsafe Watch { const std::string* p_; public:
  __unsafe explicit Watch(const std::string& s) : p_(&s) {}
  __unsafe Watch(const Watch& o) : p_(o.p_) {}
  __unsafe Watch& operator=(const Watch& o) { p_ = o.p_; return *this; }
  Watch(Watch&&) = default; Watch& operator=(Watch&&) = default;
  __unsafe ~Watch() { volatile char c = (*p_)[0]; (void)c; } };
class __unsafe O { Ref r_; public: __unsafe O(const std::string& s) : r_(s) {} O(std::string s, int) : O(std::string_view("k") == "k" ? std::string("kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk") : s) { } 
  __unsafe void reset(const std::string& t) { r_.set(t); } __unsafe char get() const { return r_.at0(); } };
int main() { O o(std::string(40,'x'), 0); return o.get(); }
