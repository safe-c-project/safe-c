// project: gRPC
// ref: https://github.com/grpc/grpc/commit/e86a074bf1e7d9822b6546412d51a32cd0167589
// cause: insert_or_assign replaces the mapped client but a view of the old client's key string stays in use
#include <cstdio>
#include <map>
#include <string>
#include <string_view>

struct XdsClient {
  std::string key;
  int refs = 1;
};

int main() {
  std::map<int, XdsClient> clients;
  clients.insert_or_assign(1, XdsClient{std::string("#server-listener-key-for-the-first-client"), 1});
  std::string_view key = clients.at(1).key;
  std::printf("%zu\n", key.size());
  // The new client replaces the dying one under the same number; the node stays, its strings do not.
  clients.insert_or_assign(1, XdsClient{std::string("#server-listener-key-for-the-replacement-client"), 2});
  std::size_t dashes = 0;
  for (char c : key)
    if (c == '-') ++dashes;
  std::printf("%zu\n", dashes);
}
