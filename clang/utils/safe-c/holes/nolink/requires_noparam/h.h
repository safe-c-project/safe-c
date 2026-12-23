#include "mutex.h"
extern struct mutex l1;
extern int g _Guarded_by(l1);
void bump(void) _Requires(&l1);
