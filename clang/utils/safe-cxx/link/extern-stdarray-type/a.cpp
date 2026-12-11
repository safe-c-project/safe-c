#include <array>
extern const std::array<int, 100> big;
int main(int argc, char **argv) { return big[argc + 1]; }
