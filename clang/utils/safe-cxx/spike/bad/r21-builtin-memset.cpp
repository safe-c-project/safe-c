// expect: '__builtin_memset' is not allowed in Safe C++
// r21: builtins skipped the library list; __builtin_memset writes past the array.
int main() { char a[4]{}; __builtin_memset(a, 1, 100); return a[0]; }
