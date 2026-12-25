// why: A `_View` borrows, so it may only live in locals and parameters. A field would let it outlive what it points to. Store something that owns its memory.
struct words {
  const char *_Owned _Nullable at;
  int n;
};
struct keep {
  struct words w;
};
