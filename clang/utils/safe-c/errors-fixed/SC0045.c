// why: Safe C refuses code that it doesn't have a rule for, instead of guessing that it is safe. Here, a count belongs on a pointer or an array.
struct s {
  int n;
  int *_Owned _Nullable __counted_by(n) x;
};
