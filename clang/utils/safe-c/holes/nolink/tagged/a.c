#define TU union _Tagged_by(kind)
#include "h.h"
long area(const struct sh *s) { if (s->kind == 1) return s->u.n; return 0; }
