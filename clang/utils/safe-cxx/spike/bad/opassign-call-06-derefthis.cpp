// expect: assigning a view through a reference
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
struct [[gsl::Pointer]] V { std::string_view sv_; V(std::string_view s) : sv_(s) {}
  void take(std::string_view s) { (*this).operator=(V(s)); } char first() const { return sv_[0]; } };
int main() { std::string k(100, 'k'); V v(k); { std::string t(100, 't'); v.take(t); } return v.first(); }
