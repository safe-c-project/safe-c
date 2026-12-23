struct outer { const struct { int v[N]; } *_Static p; };
int last(const struct outer *o);
