// UBSan's message starts with a digit: "1e+30 is outside the range of representable values".
#include <chrono>
int main() { std::chrono::duration<double> d{1e30}; return std::chrono::floor<std::chrono::seconds>(d).count() == 7; }
