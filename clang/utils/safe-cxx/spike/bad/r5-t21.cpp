// expect: raw pointer passed to unchecked library function 'strtol'; only a string literal
#include <cstdlib>
int main() { return (int)std::strtol(nullptr, nullptr, 10); }
