// expect: pointer arithmetic
// A default argument that depends on the template: checked per instantiation.
int idx() { return 9; }
struct K { static constexpr char k[] = "ab"; };
template <class T> struct C { int m(int c = *(T::k + idx())) { return c; } };
int main() { C<K> ck; return ck.m() == 77; }
