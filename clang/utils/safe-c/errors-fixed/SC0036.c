// why: The members share the same bytes. Reading `n` while the union holds `f` gives you the bits of a `float`. Test the tag first.
struct value {
  int kind;
  union _Tagged_by(kind) {
    int n _When(0);
    float f _When(1);
  };
};
int f(struct value *v) {
  return v->kind == 0 ? v->n : 0;
}
