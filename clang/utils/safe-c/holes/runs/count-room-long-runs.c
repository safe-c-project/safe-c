/* A char buffer cast to a __counted_by(n) pointer whose byte room is not a
 * multiple of the element size: 2 lines of 12 bytes need 24 of the 472 left.
 * Must not trap at any -O level. */
#include <stdlib.h>
typedef struct { unsigned beg, end, indent; } VL;
__attribute__((noinline)) __unsafe static VL* __counted_by(n)
lines_at(char* __bidi_indexable bytes, int off, unsigned n)
{
    return (VL* __bidi_indexable) (bytes + off + 8);
}
int main(int argc, char** argv) {
    (void) argv;
    char* _Owned _Nullable p = calloc(512, 1);
    if (!p) return 1;
    unsigned r = lines_at(p, 32 * argc, (unsigned) argc + 1)[1].end;
    free(_Take(p));
    return (int) r;
}
