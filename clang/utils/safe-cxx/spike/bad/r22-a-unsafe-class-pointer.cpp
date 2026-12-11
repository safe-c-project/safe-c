// expect: a raw pointer from a library function
// r22 #150: a method of an __unsafe class in a system header returned end(); *b.end() read past the vector.
#include <vector>
#include <r22/ma.h>
int main() { Buf b; return *b.end(); }
