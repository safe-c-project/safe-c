// expect: allocated object does not live long enough
// An unmarked explicit specialization of an __unsafe template may not delete.
template <class T> __unsafe int f(T x) { return (int)x; }
template <> int f<double>(double) { int* p = new int(1); delete p; return *p; }
int main() { return f(1.0); }
