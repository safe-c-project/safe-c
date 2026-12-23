#include <stdio.h>
int sum(const char *__counted_by(!n) p, int n);
int main(void) { char b[1] = {1}; printf("%d\n", sum(b, -40)); return 0; }
