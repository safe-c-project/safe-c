#include "mutex.h"
extern struct mutex l1;
struct st { int n; };
void bump(struct st *s) _Requires(l1);
