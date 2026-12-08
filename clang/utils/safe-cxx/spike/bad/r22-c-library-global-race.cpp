// expect: a library variable that is not a constant
// r22: two threads push_back to an unmarked global vector of a system header.
#include <r22/mc.h>
#include <thread>
int main() { { std::jthread t([] { for (int i = 0; i < 100000; ++i) g_vec.push_back(i); }); for (int i = 0; i < 100000; ++i) g_vec.push_back(i); } return 0; }
