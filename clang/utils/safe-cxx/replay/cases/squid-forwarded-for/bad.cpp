// project: Squid
// ref: https://github.com/squid-cache/squid/pull/129/files
// cause: CVE-2018-1000027: a request created by the proxy itself has no client connection, and the header code writes through it
#include <cstdio>
#include <memory>
#include <string>
#include <utility>

struct ConnStateData {
  std::string log_address;
};

struct ClientHttpRequest {
  std::unique_ptr<ConnStateData> _Nullable connection;
  std::string access_log_address;
  std::string indirect_client;
};

void follow_forwarded_for(ClientHttpRequest &http, const std::string &header) {
  const std::size_t comma = header.rfind(',');
  http.indirect_client = comma == std::string::npos ? header : header.substr(comma + 1);
  http.connection->log_address = http.indirect_client;
  http.access_log_address = http.connection->log_address;
}

int main() {
  ClientHttpRequest from_client;
  from_client.connection = std::make_unique<ConnStateData>();
  follow_forwarded_for(from_client, std::string("10.0.0.1,10.0.0.2"));
  ClientHttpRequest internal; // an ESI include has no client connection
  follow_forwarded_for(internal, std::string("10.0.0.3"));
  std::printf("%s\n", internal.access_log_address.c_str());
}
