// A length past the array's bound reads beyond it.
#include <string_view>
int main() {
  const char buf[] = "hi";
  std::string_view sv(buf, 10);
  return sv[9];
}
