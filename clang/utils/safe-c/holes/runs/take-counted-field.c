/* _Take of a __counted_by field keeps the bounds the count gave it. It used
 * to give a 1-element pointer and zero the count, so t[4] trapped though the
 * buffer has 16 bytes (md4c's block bytes, pool and buffers). */
#include <stdlib.h>
struct S { char* _Owned _Nullable __counted_by_or_null(n) p; int n; };
int main(void) {
    struct S s = { 0 };
    char* _Owned _Nullable q = malloc(16);
    if (!q) return 1;
    _Set(s.p, s.n, _Take(q), 16);
    char* _Owned _Nullable t = _Take(s.p);
    int r = 0;
    if (t) { t[15] = 1; r = t[15]; }
    free(_Take(t));
    return r - 1;
}
