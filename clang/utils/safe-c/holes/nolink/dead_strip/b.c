#include <stdio.h>
int sum(const int *p);
int main(void) { int b = 1; printf("%d\n", sum(&b)); return 0; }
