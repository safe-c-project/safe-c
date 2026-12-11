// expect: a global built at run time
#include <stdexcept>
#include <string>
std::string read();
const std::string a = read();
const std::logic_error b("boom");
std::string read() { return b.what(); }
int main() { return a.size(); }
