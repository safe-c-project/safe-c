// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
#include <any>
#include <functional>
#include <string>
#include <string_view>
#include <thread>
int main() { std::any a = std::string("abc"); std::string &r = std::any_cast<std::string &>(a); a = 5; return (int)r.size(); }
