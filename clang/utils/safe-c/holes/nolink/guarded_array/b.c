#include "mutex.h"
struct mutex l2 = MUTEX_INIT;
extern int t[2] _Guarded_by(l2);
int bump(void) _Excludes(&l2);
int bump(void) { mutex_lock(&l2); int v = ++t[0]; mutex_unlock(&l2); return v; }
