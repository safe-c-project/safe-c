// expect: raw pointer passed to unchecked library function 'atoi'; only a string literal o
#include <cstdlib>
int main() { return std::atoi(nullptr); }
