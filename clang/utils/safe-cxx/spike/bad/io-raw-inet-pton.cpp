// expect: raw pointer passed to 'inet_pton' is not allowed in Safe C++; use safe::address::parse from <safe/address.hpp>
// inet_pton into &addr.sin_addr was once accepted.
#include <arpa/inet.h>
#include <netinet/in.h>
int main() {
  sockaddr_in addr{};
  return inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
}
