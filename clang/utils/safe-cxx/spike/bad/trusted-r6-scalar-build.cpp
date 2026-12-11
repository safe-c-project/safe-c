// expect: does not live long enough
// Safe, but refused on purpose: the exemption that let a scalar handed to a
// library build (emplace, make_unique) lend nothing when every constructor
// takes it by value was removed (exemption audit; round 20 found holes in it).
// Build the object first: v.push_back(Own(4)).
// Round 6 follow-up: a scalar handed to a library build of an __unsafe class whose constructors take it by value lends nothing.
#include <memory>
#include <optional>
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
// Own: owns one heap int through a raw pointer. Assignment relies on T13 (no self-assignment).
class __unsafe [[gsl::Owner]] Own {
  int *p_;

public:
  __unsafe explicit Own(int v = 0) : p_(new int(v)) {}
  __unsafe ~Own() { delete p_; }
  __unsafe Own(const Own& o) : p_(new int(*o.p_)) {}
  __unsafe Own(Own&& o) noexcept : p_(std::exchange(o.p_, nullptr)) {}
  __unsafe Own& operator=(const Own& o) { delete p_; p_ = new int(*o.p_); return *this; }
  __unsafe Own& operator=(Own&& o) noexcept { delete p_; p_ = std::exchange(o.p_, nullptr); return *this; }
  __unsafe int get() const { return p_ ? *p_ : -1; }
  bool operator==(const Own& o) const { return get() == o.get(); }
};
int main() { std::optional<Own> o; o.emplace(3); std::vector<Own> v; int i = 3; v.emplace_back(i); v.emplace_back(4); auto u = std::make_unique<Own>(3); return o->get() + v[0].get() + u->get() - 9; }
