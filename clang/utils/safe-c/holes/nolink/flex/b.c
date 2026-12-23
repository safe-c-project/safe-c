#include <stdio.h>
struct s { int n; const int *__counted_by(40) _Static p; };
extern const struct s tab[1];
int main(void) { printf("%d\n", tab[0].p[9]); return 0; }
