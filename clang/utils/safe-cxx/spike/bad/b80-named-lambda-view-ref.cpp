// expect: a variable whose type holds a borrow inside a class
#include <string>
#include <string_view>
#include <vector>
int main() { std::string s = "ab"; std::string_view sv = s; auto f = [&sv] { return sv.size(); }; s += std::string(100, (char)120); return (int)f(); }
