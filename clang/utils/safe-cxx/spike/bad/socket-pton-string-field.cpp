// expect: raw pointer passed to unchecked library function 'inet_pton'; only a string lite
// inet_pton writes 16 raw bytes over a std::string field, breaking its pointer.
#include <arpa/inet.h>
#include <string>
#include <utility>
int main() {
  std::pair<std::string, int> pr(std::string(40, 'x'), 1);
  inet_pton(AF_INET6, "1:2:3:4:5:6:7:8", &pr.first);
  return pr.first[0];
}
