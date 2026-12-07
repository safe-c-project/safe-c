// expect: 'sv' points into 's', which a later call may move or free before 'sv' is used
// T7/T14: unique_ptr<B> emplaced into an optional? Use a function returning unique_ptr<B> to a local.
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
// B: trusted base with a defaulted virtual destructor. D: borrows a string mutably and frees its buffer when destroyed (T14).
class __unsafe B { public: B() = default; virtual ~B() = default; virtual char tag() const { return 0; } };
class __unsafe D : public B { std::string* s_;
public: __unsafe explicit D(std::string& s) : s_(&s) {}  // T6(a): borrows its argument
  D(const D&) = delete; D& operator=(const D&) = delete; D(D&&) = delete; D& operator=(D&&) = delete;
  __unsafe ~D() override { s_->clear(); s_->shrink_to_fit(); } };
// M: movable; a moved-from M owns nothing and its destructor does nothing.
class __unsafe M { std::string* s_;
public: __unsafe explicit M(std::string& s) : s_(&s) {}  // T6(a)
  M(const M&) = delete; M& operator=(const M&) = delete;
  __unsafe M(M&& o) : s_(o.s_) { o.s_ = nullptr; }  // T6(d): takes over what o borrows
  M& operator=(M&&) = delete;
  __unsafe ~M() { if (s_) { s_->clear(); s_->shrink_to_fit(); } } };
class __unsafe PB { SMut m_; public: __unsafe explicit PB(std::string& s) : m_(s) {} };
class __unsafe PD : public PB { public: __unsafe explicit PD(std::string& s) : PB(s) {} };
int main(int argc, char**) { std::string s(40, 'x'); std::string t(40, 'y'); std::string_view sv; { std::unique_ptr<B> u = argc > 5 ? std::make_unique<B>() : std::unique_ptr<B>(std::make_unique<D>(s)); sv = s; } return sv[0] + t[0]; }
