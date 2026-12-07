// A member array's default initializer can be replaced by one without a terminator.
#include <string>
struct S {
  char b[2] = {'a', 0};
};
int main() {
  const S s{{'h', 'i'}};
  std::string str(s.b);
  return (int)str.size();
}
