// expect: __unsafe on a later declaration only
// __unsafe on an out-of-line member definition only is refused.
class __unsafe C { public: __unsafe int g() const; int h() const; };
__unsafe int C::h() const { int* p = new int(1); delete p; return *p; }
int C::g() const { int* p = new int(1); delete p; return *p; }
int main() { C c; return c.h() + c.g(); }
