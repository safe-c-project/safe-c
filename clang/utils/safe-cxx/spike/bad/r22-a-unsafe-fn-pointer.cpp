// expect: a raw pointer from a library function
// r22 #150: an __unsafe function in a system header returned one past the end.
#include <vector>
#include <r22/ma2.h>
int main() { std::vector<int> v(4); return *vec_end(v); }
