#include <stdio.h>
int sum(const int *__counted_by((unsigned char)n) p, int n);
int main(int argc, char **argv) { int b[1] = {1}; printf("%d\n", sum(b, 256 + argc)); return 0; }
