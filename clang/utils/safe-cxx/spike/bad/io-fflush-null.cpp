// expect: fflush other than fflush(stdout) and fflush(stderr) is not allowed
// Only the standard streams are listed.
#include <cstdio>
int main() { return std::fflush(nullptr); }
