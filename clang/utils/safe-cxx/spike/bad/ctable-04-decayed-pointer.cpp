// expect: indexing a C array or raw pointer
// The table decayed to a pointer has no bound to check against.
static constexpr char kEnc[] = "ABCDEFGH";
int main(int argc, char**) {
  const char* p = kEnc;
  return p[argc + 8];
}
