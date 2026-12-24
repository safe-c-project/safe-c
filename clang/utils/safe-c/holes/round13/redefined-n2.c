// expect: SC0047
#include <stdlib.h>
#include <unistd.h>
void *_Owned _Nullable _Znwm(unsigned long n) { write(2, "my new\n", 7); return calloc(1, 1); }
