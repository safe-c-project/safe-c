#include "mutex.h"
#include <stdio.h>
struct mutex l1 = MUTEX_INIT;
int t[2] _Guarded_by(l1);
extern struct mutex l2;
int bump(void) _Excludes(&l2);
int main(void) { mutex_lock(&l1); t[0]++; mutex_unlock(&l1); printf("%d\n", bump()); return 0; }
