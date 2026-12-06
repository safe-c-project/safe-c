/* 20 bytes left, 2 lines of 12 bytes need 24: the cast must trap. */
#include <stdlib.h>
typedef struct { unsigned beg, end, indent; } VL;
__attribute__((noinline)) __unsafe static VL* __counted_by(n)
lines_at(char* __bidi_indexable bytes, int off, unsigned n)
{
    return (VL* __bidi_indexable) (bytes + off);
}
int main(void) {
    char* _Owned _Nullable p = calloc(20, 1);
    if (!p) return 1;
    unsigned r = lines_at(p, 0, 2)[1].indent;
    free(_Take(p));
    return (int) r;
}
