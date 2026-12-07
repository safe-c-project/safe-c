// expect: raw pointer passed to unchecked library function 'strlen'; only a string literal
#include <cstring>
int main() { return (int)std::strlen(nullptr); }
