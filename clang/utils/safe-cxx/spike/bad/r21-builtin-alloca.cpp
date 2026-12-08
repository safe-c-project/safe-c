// expect: '__builtin_alloca' is not allowed in Safe C++
// r21: __builtin_alloca of 8 GiB jumps past the stack guard page.
int main() { void *p = __builtin_alloca(1ull << 33); return p == nullptr; }
