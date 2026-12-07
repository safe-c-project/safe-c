// Folds into owning values, and inet_pton into an address struct.
#include <arpa/inet.h>
#include <netinet/in.h>
#include <numeric>
#include <string>
#include <vector>
int main() {
  std::vector<std::string> v{"a", "b", "c"};
  std::string all = std::accumulate(v.begin(), v.end(), std::string());
  std::vector<int> n{1, 2, 3};
  int t = std::reduce(n.begin(), n.end(), 0);
  sockaddr_in a{};
  inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
  sockaddr_in6 a6{};
  inet_pton(AF_INET6, "::1", &a6.sin6_addr);
  return (all == "abc" && t == 6) ? 0 : 1;
}
