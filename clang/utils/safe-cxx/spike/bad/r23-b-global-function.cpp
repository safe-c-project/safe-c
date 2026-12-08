// expect: library variable 'g_fn'
// r23: a const std::function global returns a reference into state nothing tracks.
#include <r23/lg.h>
int main() { int &r = g_fn()[0]; g_fn().resize(1000); return r; }
