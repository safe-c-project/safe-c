#include "h.h"
#include <stdio.h>
struct mutex l1 = MUTEX_INIT;
int g _Guarded_by(l1);
int main(void) { mutex_lock(&l1); bump(); printf("%d\n", g); mutex_unlock(&l1); return 0; }
