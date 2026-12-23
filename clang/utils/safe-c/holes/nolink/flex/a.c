struct s { int n; const int *_Static p; };
static const int one = 1;
const struct s tab[1] = {{1, &one}};
