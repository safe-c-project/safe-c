#include <stdio.h>
#include "arena.h"
struct node { long n; struct node *_Nullable _In_pool next; };
struct num { long a; long b; };
int main(void) {
  struct arena *_Owned _Nullable a = arena_new(4096);
  if (!a) return 0;
  struct node *_Nullable n = ARENA_ALLOC(a, struct node);
  if (n && a->head_) {
    a->head_->used = 0;
    struct num *_Nullable m = ARENA_ALLOC(a, struct num);
    if (m) { m->b = 0x41414141; if (n->next) printf("%ld\n", n->next->n); }
  }
  arena_free(a);
  return 0;
}
