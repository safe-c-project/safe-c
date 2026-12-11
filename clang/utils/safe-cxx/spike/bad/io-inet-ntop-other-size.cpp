// expect: raw pointer passed to 'inet_ntop' is not allowed in Safe C++
// The length is another string's: inet_ntop writes past ip.
#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>
int main() {
  sockaddr_in6 a{};
  std::string ip(4, '\0');
  std::string other(INET6_ADDRSTRLEN, '\0');
  return inet_ntop(AF_INET6, &a.sin6_addr, ip.data(), other.size()) != nullptr;
}
