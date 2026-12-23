#include <stdio.h>
#include "arena.h"
struct node { long n; struct node *_Nullable _In_pool next; };
int main(void) {
  struct arena *_Owned _Nullable a = arena_new(4096);
  if (!a) return 0;
  struct node *_Nullable n = ARENA_ALLOC(a, struct node);
  if (n && a->head_ && a->head_->mem && a->head_->cap > 16) {
    for (int i = 8; i < 12; i++) a->head_->mem[i] = 0x41;
    if (n->next) printf("%ld\n", n->next->n);
  }
  arena_free(a);
  return 0;
}
