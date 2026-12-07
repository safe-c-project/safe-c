// expect: function declared 'noreturn' should not return
// A [[noreturn]] function that returns runs into code compiled as unreachable.
[[noreturn]] void die(int code) {
  if (code)
    throw code;
}
int main() { die(0); }
