// expect: raw pointer passed to unchecked library function 'strcmp'; only a string literal
#include <cstring>
int main() { return std::strcmp(NULL, "a"); }
