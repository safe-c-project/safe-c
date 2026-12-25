// why: This attribute would remove the bounds checks that keep the function safe. If you need it for a hot loop, mark the function `__unsafe` so that it shows up in a review.
int f(void) {
  return 1;
}
