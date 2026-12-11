// expect: 'e' points into 'v', which a later call may move or free before 'e' is used
// T7/T14: a pure interface I with a defaulted virtual destructor; unique_ptr<I> holding an implementation that frees the borrowed vector.
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <memory>
#include <utility>
#include <variant>
#include <tuple>
#include <functional>
#include <algorithm>
#include <numeric>
#include <ranges>
#include <array>
#include <deque>
#include <span>
// Ref: views a string. T6: keeps only the address of its const& argument; copies copy that address.
class __unsafe Ref { const std::string* p_;
public:
  __unsafe explicit Ref(const std::string& s) : p_(&s) {}
  __unsafe Ref(const Ref& o) : p_(o.p_) {}
  __unsafe Ref& operator=(const Ref& o) { p_ = o.p_; return *this; }
  __unsafe void set(const std::string& s) { p_ = &s; }
  __unsafe char at0() const { return (*p_)[0]; } };
// IRef: like Ref but converts implicitly from a string.
class __unsafe IRef { const std::string* p_;
public:
  __unsafe IRef(const std::string& s) : p_(&s) {}
  __unsafe IRef(const IRef& o) : p_(o.p_) {}
  __unsafe IRef& operator=(const IRef& o) { p_ = o.p_; return *this; }
  __unsafe char at0() const { return (*p_)[0]; } };
// Watch: reads the string it views when destroyed (T14 allows it).
class __unsafe Watch { const std::string* p_;
public:
  __unsafe explicit Watch(const std::string& s) : p_(&s) {}
  __unsafe Watch(const Watch& o) : p_(o.p_) {}
  __unsafe Watch& operator=(const Watch& o) { p_ = o.p_; return *this; }
  Watch(Watch&&) = default; Watch& operator=(Watch&&) = default;
  __unsafe ~Watch() { volatile char c = (*p_)[0]; (void)c; } };
// SMut: clears and frees the string it borrows mutably when destroyed (T14 allows it).
class __unsafe SMut { std::string* s_;
public:
  __unsafe explicit SMut(std::string& s) : s_(&s) {}
  SMut(const SMut&) = delete; SMut& operator=(const SMut&) = delete; SMut(SMut&&) = delete; SMut& operator=(SMut&&) = delete;
  __unsafe ~SMut() { s_->clear(); s_->shrink_to_fit(); }
  __unsafe void grow() { s_->append(1000, 'g'); } };
class __unsafe I { public: I() = default; virtual ~I() = default; virtual int f() const = 0; };
class __unsafe Impl : public I { std::vector<int>* v_;
public: __unsafe explicit Impl(std::vector<int>& v) : v_(&v) {}  // T6(a)
  Impl(const Impl&) = delete; Impl& operator=(const Impl&) = delete; Impl(Impl&&) = delete; Impl& operator=(Impl&&) = delete;
  __unsafe ~Impl() override { v_->clear(); v_->shrink_to_fit(); }  // T14: may change what it borrows
  __unsafe int f() const override { return (int)v_->size(); } };
int main() { std::vector<int> v(40, 7); std::unique_ptr<I> u = std::make_unique<Impl>(v); const int& e = v[0]; u = nullptr; return e; }
