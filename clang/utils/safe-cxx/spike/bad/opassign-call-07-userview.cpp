// expect: local variable 't' does not live long enough
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <span>
#include <optional>
struct [[gsl::Pointer]] V { std::string_view sv_; V(std::string_view s) : sv_(s) {} char first() const { return sv_[0]; } };
int main() { std::string k(100, 'k'); V v(k); { std::string t(100, 't'); V w(t); v.operator=(w); } return v.first(); }
