// expect: a raw pointer from a [[gsl::Owner]] class
// r22: safe::result::operator-> is allowed only as r->m; called by name it hands out the pointer.
// flags: -std=c++17
#include <safe/result.hpp>
#include <string>
int main() { safe::result<std::string> r(std::string("x")); auto *p = r.operator->(); return (int)p->size(); }
