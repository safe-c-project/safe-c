// expect: raw pointer passed to unchecked library function 'inet_pton'; only a string lite
// inet_pton writes 4 raw bytes over a unique_ptr field, which is then freed.
#include <arpa/inet.h>
#include <memory>
struct S {
  std::unique_ptr<int> p;
  int pad = 0;
};
int main() {
  S s{std::make_unique<int>(1), 0};
  inet_pton(AF_INET, "1.2.3.4", &s.p);
  return 0;
}
