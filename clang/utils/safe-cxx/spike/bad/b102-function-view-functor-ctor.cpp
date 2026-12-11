// expect: a std::function holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
struct [[gsl::Pointer]] V { std::string_view s; V(std::string_view s) : s(s) {} int operator()() const { return (int)s.size(); } };
int main() { std::string t = "abc"; std::function<int()> f(V{t}); return f(); }
