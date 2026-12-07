// expect: a std::any holding a reference, view, iterator or a lambda that borrows
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int main() { std::any a; { std::string t = "abc"; a = std::string_view(t); } return (int)std::any_cast<std::string_view>(a).size(); }
