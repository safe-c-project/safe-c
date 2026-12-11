// expect: a call to a function marked [[clang::unsafe_buffer_usage]]
// A constructor marked [[clang::unsafe_buffer_usage]].
struct Buf {
  [[clang::unsafe_buffer_usage]] Buf(int n);
  Buf() = default;
};

int main() {
  Buf b(4);
  (void)b;
}
