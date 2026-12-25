// why: After the cast, the bytes of `n` would be used as a pointer. Make a new struct and set its fields.
struct a {
  long n;
};
struct b {
  long n;
};
struct a f(struct b *b) {
  return (struct a){.n = b->n};
}
