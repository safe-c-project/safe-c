// project: HHVM
// ref: https://github.com/facebook/hhvm/commit/4bff3bfbe90d10451e4638c2118d1ad1117bb3e3
// fix: CVE-2018-6340: build the key as a string
#include <array>
#include <cstdio>
#include <string>
#include <vector>

struct Server {
  std::string hostname;
  int port = 0;
};

std::string stats_key(const Server &server) {
  std::string result = server.hostname;
  result += ":";
  result += std::to_string(server.port);
  return result;
}

int main() {
  std::vector<Server> servers(2);
  servers[0].hostname = std::string("10.0.0.1");
  servers[0].port = 11211;
  servers[1].hostname = std::string("memcached-cluster-0042.region-1.example.org");
  servers[1].port = 11211;
  std::size_t total = 0;
  for (const Server &server : servers) total += stats_key(server).size();
  std::printf("%zu\n", total);
}
