// expect: a mutable global or static variable
// thread_local is refused where it is defined, so its extern is too.
extern thread_local int g_tl;
int main() { g_tl = 1; return g_tl; }
