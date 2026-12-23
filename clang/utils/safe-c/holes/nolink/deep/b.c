#define N 12
#include "h.h"
#include <stdio.h>
extern const struct s9 x;
int main(void) { printf("%d\n", x.a.a.a.a.a.a.a.a.p[11]); return 0; }
