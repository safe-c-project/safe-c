// A run-time index past the end of a const table traps.
static constexpr char hexDigits[] = "0123456789abcdef";
int main(int argc, char**) { return hexDigits[argc + 16]; }
