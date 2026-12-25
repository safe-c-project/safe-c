// project: Envoy
// ref: https://github.com/envoyproxy/envoy/commit/db44f5ca246338e875c9d7dac27492a0b571976d
// fix: close the connections while all members are alive
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

using AddressMap = std::map<std::string, int>;

struct Connection {
  std::string upstream;
};
struct Handler {
  std::vector<Connection> connections;
  AddressMap by_address;
  void close_all() {
    for (const Connection &c : connections) std::printf("reconnect %d\n", by_address.contains(c.upstream) ? 1 : 0);
    connections.clear();
  }
};

int main() {
  Handler h;
  h.by_address.insert_or_assign(std::string("envoy://internal_listener_with_a_long_name"), 1);
  h.connections.push_back(Connection{std::string("envoy://internal_listener_with_a_long_name")});
  h.close_all();
  std::printf("%zu\n", h.connections.size());
}
