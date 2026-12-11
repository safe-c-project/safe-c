// expect: __unsafe on a later declaration only
// __unsafe must appear on the first declaration: callers of an unmarked
// declaration are checked against it.
int f(double);
__unsafe int f(double) { int* p = new int(1); delete p; return *p; }
int main() { return f(1.0); }
