union _Tagged_by(kind) uu { double d _When(0); long n _When(1); };
struct sh { int kind; int other; union uu u; };
long area(const struct sh *s) { if (s->kind == 1) return s->u.n; return 0; }
