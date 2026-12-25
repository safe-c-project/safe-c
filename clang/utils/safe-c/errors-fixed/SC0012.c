// why: `b` could come from another pool, or from no pool. Then `a->next` would dangle when `b`'s memory goes. `_In_pool_of(a)` makes every caller show that both are in the same pool.
struct node {
  struct node *_In_pool _Nullable next;
};
void link(struct node *a,
          struct node *_In_pool_of(a) b) {
  a->next = b;
}
