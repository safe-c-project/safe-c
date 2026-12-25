// why: A constructor runs before `main`, in an order the linker picks, so it can use a global that isn't ready yet. Call the function from `main`.
static void before(void) {}
int main(void) {
  before();
  return 0;
}
