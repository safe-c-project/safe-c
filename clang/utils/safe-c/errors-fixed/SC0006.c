// why: Every allocator has its own function that gives the memory back. `free` on a `FILE` leaves the file open and can corrupt the heap.
#include <stdio.h>
#include <stdlib.h>
void f(void) {
  FILE *_Owned _Nullable in = fopen("a.txt", "r");
  if (in) fclose(in);
}
