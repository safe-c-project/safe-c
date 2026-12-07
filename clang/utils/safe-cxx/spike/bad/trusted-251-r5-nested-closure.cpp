// expect: the call's copy of the callable does not live long enough
// Round 5: the algorithm takes the callable by value and its copy dies when the call returns; elements must not keep borrows of it.
// Trusted classes used by the probes. Each keeps the T6 promises.
#include <string>
#include <vector>
#include <cstdio>
// Borrows a string; reads it in const members.
class __unsafe Ref {
  const std::string* p_ = nullptr;
public:
  Ref() = default;
  __unsafe explicit Ref(const std::string& s) : p_(&s) {}
  __unsafe void Set(const std::string& s) { p_ = &s; }
  __unsafe int Len() const { return p_ ? (int)p_->size() : -1; }
  __unsafe int Sum() const { int t = 0; if (p_) for (char c : *p_) t += c; return t; }
};
// Borrows an int, reads it.
class __unsafe IRef {
  const int* p_ = nullptr;
public:
  IRef() = default;
  __unsafe explicit IRef(const int& x) : p_(&x) {}
  __unsafe void Set(const int& x) { p_ = &x; }
  __unsafe int Get() const { return p_ ? *p_ : -1; }
};
// Borrows a vector and appends to it.
class __unsafe Sink {
  std::vector<int>* v_;
public:
  __unsafe explicit Sink(std::vector<int>& v) : v_(&v) {}
  __unsafe void Put(int x) { v_->push_back(x); }
  __unsafe int First() const { return v_->empty() ? -1 : (*v_)[0]; }
};
#include <algorithm>
#include <numeric>
#include <functional>
#include <ranges>
#include <variant>
#include <tuple>
#include <optional>
#include <deque>
#include <array>
#include <span>
#include <memory>
#include <iterator>
// Borrows a string's character buffer; reads it in const members.
class __unsafe Chars {
  const char* p_ = nullptr;
  std::size_t n_ = 0;
public:
  Chars() = default;
  __unsafe explicit Chars(const std::string& s) : p_(s.data()), n_(s.size()) {}
  __unsafe int Sum() const { int t = 0; for (std::size_t i = 0; i < n_; ++i) t += p_[i]; return t; }
};
// Appends to a borrowed vector when destroyed.
class __unsafe Appender {
  std::vector<int>* v_;
public:
  __unsafe explicit Appender(std::vector<int>& v) : v_(&v) {}
  Appender(const Appender&) = default;
  Appender(Appender&&) = default;
  Appender& operator=(const Appender&) = default;
  Appender& operator=(Appender&&) = default;
  __unsafe ~Appender() { v_->push_back(1); }
};
#define LONG std::string(40, 'x')
int main() {
  std::vector<IRef> rs(2);
  auto inner = [v = std::vector<int>{1, 2, 3}](IRef& r) { r.Set(v[0]); };
  { auto outer = [inner](IRef& r) { inner(r); }; std::ranges::for_each(rs, outer); }
  return rs[1].Get() & 1;
}
