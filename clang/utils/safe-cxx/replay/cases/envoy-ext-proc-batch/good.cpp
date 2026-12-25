// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-68cv-hq5f-g6xv
// fix: stop when the stream is gone
#include <cstdio>
#include <map>
#include <string>
#include <vector>

struct Server;
struct Stream {
  std::string name;
  int received = 0;
  void on_message(Server &server, const std::string &message);
};
struct Server {
  std::map<int, Stream> streams;
};
void Stream::on_message(Server &server, const std::string &message) {
  ++received;
  if (message == "unexpected") server.streams.erase(1);
}

void on_data(Server &server, const std::vector<std::string> &batch) {
  for (const std::string &m : batch) {
    if (!server.streams.contains(1)) return;
    Stream stream = server.streams.at(1);
    stream.on_message(server, m);
    if (server.streams.contains(1)) server.streams.insert_or_assign(1, stream);
  }
}

int main() {
  Server s;
  s.streams.insert_or_assign(1, Stream{std::string("ext_proc stream with a long name"), 0});
  std::vector<std::string> batch;
  batch.push_back(std::string("unexpected"));
  batch.push_back(std::string("unexpected"));
  on_data(s, batch);
  std::printf("%zu\n", s.streams.size());
}
