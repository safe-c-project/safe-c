#pragma once
#include <string>
// A view class whose named method re-points it, as operator= would.
class [[gsl::Pointer]] Ref {
  const std::string *s_;
public:
  explicit Ref(const std::string &s) : s_(&s) {}
  void reset(const std::string &s) { s_ = &s; }
  Ref &operator<<=(const std::string &s) { s_ = &s; return *this; }
  char first() const { return (*s_)[0]; }
};
