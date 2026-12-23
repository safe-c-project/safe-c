#include "h.h"
#include <stdio.h>
struct mutex l1 = MUTEX_INIT;
struct st g _Guarded_by(l1);
int main(void) { mutex_lock(&l1); bump(&g); printf("%d\n", g.n); mutex_unlock(&l1); return 0; }
