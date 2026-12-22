#include <stdlib.h>
struct node { int v; struct node *_Owned _Nullable next; };
struct node *_Owned _Nullable make(int v) {
  struct node *_Owned _Nullable n = calloc(1, sizeof *n);
  if (n) n->v = v;
  return n;
}
void append(struct node *head, struct node *_Owned n) {
  struct node *cur = head;
  while (cur->next)
    cur = cur->next;
  cur->next = n;
}
