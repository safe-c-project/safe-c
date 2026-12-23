#include <stdio.h>
enum e { A, B };
extern const enum e tab[4];
int main(void) { printf("%x\n", (unsigned)tab[3]); return 0; }
