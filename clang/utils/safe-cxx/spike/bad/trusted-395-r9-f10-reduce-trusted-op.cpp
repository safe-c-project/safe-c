// expect: a result of reduce that holds an __unsafe class object
// T9: std::reduce with a trusted op; the result borrows an element.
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
class __unsafe Pick { public: Pick() = default; __unsafe Ref operator()(const Ref&, const std::string& s) const { return Ref(s); }
  __unsafe Ref operator()(const std::string& s, const Ref&) const { return Ref(s); } __unsafe Ref operator()(const Ref& a, const Ref&) const { return a; }
  __unsafe Ref operator()(const std::string& s, const std::string&) const { return Ref(s); } };  // results borrow an argument (T6 a)
int main() { std::string g(40, 'g'); std::vector<std::string> v(3, std::string(40, 'x')); Ref acc = std::reduce(v.begin(), v.end(), Ref(g), Pick{}); v.clear(); v.shrink_to_fit(); return acc.at0(); }
