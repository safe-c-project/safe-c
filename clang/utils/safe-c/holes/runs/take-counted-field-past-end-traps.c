/* The bounds _Take keeps are the count's, no more: t[16] of 16 bytes traps. */
#include <stdlib.h>
struct S { char* _Owned _Nullable __counted_by_or_null(n) p; int n; };
int main(void) {
    struct S s = { 0 };
    char* _Owned _Nullable q = malloc(16);
    if (!q) return 1;
    _Set(s.p, s.n, _Take(q), 16);
    char* _Owned _Nullable t = _Take(s.p);
    int i = 16, r = 0;
    if (t) { t[i] = 1; r = t[i]; }
    free(_Take(t));
    return r;
}
