// A negative run-time index into a const table traps.
static constexpr int kPow[] = {1, 10, 100, 1000};
int main(int argc, char**) { return kPow[argc - 2]; }
