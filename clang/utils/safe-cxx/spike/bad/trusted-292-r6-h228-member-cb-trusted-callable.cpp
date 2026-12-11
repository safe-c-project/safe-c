// expect: the call's copy of the callable does not live long enough
// Round 6: a trusted member or constructor takes a callable or object by value; it lends its own state to the elements and dies at return.
#include <vector>
#include <string>
#include <string_view>
#include <optional>
#include <memory>
#include <variant>
#include <algorithm>
#include <ranges>
#include <functional>
#include <map>
#include <array>
#include <span>
#include <cstdio>
#include <utility>
// Ref: borrows an int, reads it.
class __unsafe Ref {
  const int* p_;
public:
  __unsafe explicit Ref(const int& x [[clang::lifetimebound]]) : p_(&x) {}
  __unsafe int get() const { return *p_; }
  __unsafe const int& ref() const [[clang::lifetimebound]] { return *p_; }
};
// MRef: borrows an int mutably.
class __unsafe MRef {
  int* p_;
public:
  __unsafe explicit MRef(int& x [[clang::lifetimebound]]) : p_(&x) {}
  __unsafe void set(int v) { *p_ = v; }
  __unsafe int get() const { return *p_; }
  __unsafe void rebind(int& x) { p_ = &x; }
};
// SRef: borrows a string.
class __unsafe SRef {
  const std::string* p_;
public:
  __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe std::string_view view() const [[clang::lifetimebound]] { return *p_; }
  __unsafe size_t size() const { return p_->size(); }
};
// Box: owns heap ints, returns references into itself.
class __unsafe Box {
  std::vector<int> d_;
public:
  Box() = default;
  void push(int v) { d_.push_back(v); }
  const int& at(size_t i) const [[clang::lifetimebound]] { return d_.at(i); }
  int& operator[](size_t i) [[clang::lifetimebound]] { return d_.at(i); }
  size_t size() const { return d_.size(); }
};
// Bag: owns ints and string views of strings it is lent; each() hands every element to f.
class __unsafe Bag { std::vector<int> d_; std::vector<SRef> r_;
public: Bag() = default;
  void push(int v) { d_.push_back(v); }
  __unsafe void lend(const std::string& s) { r_.push_back(SRef(s)); }
  template <class F> void each(F f) { for (int& e : d_) f(e); }
  template <class F> __unsafe void eachRef(F f) { for (SRef& e : r_) f(e); }
  __unsafe char first3() const { return r_.empty() ? 0 : r_[0].view()[3]; }
  size_t size() const { return d_.size(); } };
class __unsafe Bag2 { std::vector<SRef> r_;
public: Bag2() = default;
  __unsafe void lend(const std::string& s) { r_.push_back(SRef(s)); }
  template <class F> __unsafe void eachFwd(F&& f) { for (SRef& e : r_) f(e); }
  __unsafe void eachFn(const std::function<void(SRef&)>& f) { for (SRef& e : r_) f(e); }
  template <class F> __unsafe explicit Bag2(F f) { r_.push_back(SRef(std::string())); for (SRef& e : r_) f(e); }
  __unsafe char first3() const { return r_.empty() ? 0 : r_[0].view()[3]; } };
class __unsafe Bag3 { std::vector<SRef> r_;
public: Bag3() = default;
  __unsafe void lend(const std::string& s) { r_.push_back(SRef(s)); }
  template <class S> __unsafe void fill(S src) { for (SRef& e : r_) src.lendTo(e); }
  __unsafe char first3() const { return r_.empty() ? 0 : r_[0].view()[3]; } };
class __unsafe Bag4 { std::vector<SRef> r_; std::vector<int> d_{1};
public: Bag4() = default;
  __unsafe void lend(const std::string& s) { r_.push_back(SRef(s)); }
  __unsafe void eachFnV(std::function<void(SRef&)> f) { for (SRef& e : r_) f(e); }
  template <class F> __unsafe F eachRet(F f) { for (int& e : d_) f(e); return f; }
  void grow() { for (int i = 0; i < 100; ++i) d_.push_back(i); }
  __unsafe char first3() const { return r_.empty() ? 0 : r_[0].view()[3]; } };
template <class T> class __unsafe TBag { std::vector<T> r_;
public: TBag() = default;
  __unsafe void lend(const std::string& s) { r_.push_back(T(s)); }
  template <class F> __unsafe void each(F f) { for (T& e : r_) f(e); }
  __unsafe char first3() const { return r_.empty() ? 0 : r_[0].view()[3]; } };
class __unsafe TL { std::string t = std::string(40, 't'); public: TL() = default; void operator()(SRef& e) const { e = SRef(t); } };
int main() { std::string L(40, 'L'); Bag b; b.lend(L); b.eachRef(TL{}); return b.first3(); }
