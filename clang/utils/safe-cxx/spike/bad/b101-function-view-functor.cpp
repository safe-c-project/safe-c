// expect: a variable whose destructor may read what it borrows, holding a borrow of a variable declared after it
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
struct [[gsl::Pointer]] V { std::string_view s; V(std::string_view s) : s(s) {} int operator()() const { return (int)s.size(); } };
int main() { std::function<int()> f; { std::string t = "abc"; f = V(t); } return f(); }
