// argv[argc] is the null terminator, not an argument: past argc traps.
#include <string>
int main(int argc, char *argv[]) { return (int)std::string(argv[argc]).size(); }
