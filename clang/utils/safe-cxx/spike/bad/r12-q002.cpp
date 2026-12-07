// expect: a static or global whose destructor may run user code
#include <stdexcept>
#include <string>
extern const std::runtime_error b;
const std::string a = b.what();
const std::runtime_error b("boom");
int main() { return a.size(); }
