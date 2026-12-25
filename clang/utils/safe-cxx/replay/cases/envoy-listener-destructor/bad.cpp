// project: Envoy
// ref: https://github.com/envoyproxy/envoy/commit/db44f5ca246338e875c9d7dac27492a0b571976d
// cause: closing connections in a destructor looks up a member map that was already destroyed
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

using AddressMap = std::map<std::string, int>;

class Connection {
public:
  Connection(const AddressMap &by_address, std::string upstream) : by_address_(by_address), upstream_(std::move(upstream)) {}
  ~Connection() { std::printf("reconnect %d\n", by_address_.contains(upstream_) ? 1 : 0); }

private:
  const AddressMap &by_address_;
  std::string upstream_;
};
struct Handler {
  std::vector<std::unique_ptr<Connection>> connections;
  AddressMap by_address;
};

int main() {
  Handler h;
  h.by_address.insert_or_assign(std::string("envoy://internal_listener_with_a_long_name"), 1);
  h.connections.push_back(std::make_unique<Connection>(h.by_address, std::string("envoy://internal_listener_with_a_long_name")));
  std::printf("%zu\n", h.connections.size());
}
