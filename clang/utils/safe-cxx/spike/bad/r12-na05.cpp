// expect: a field without a default value ('b')
#include <memory>
#include <optional>
#include <string>
#include <vector>
enum class E : unsigned char { A, B };
enum F { X, Y };
struct S {
  bool b;
  F f;
  int i;
};
struct T {
  bool b;
  T() {}
};
int main() {
  std::vector<T> v(3);
  return v[1].b ? 1 : 2;
}
