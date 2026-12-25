// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-68cv-hq5f-g6xv
// cause: CVE-2026-47207: the first message of a batch destroys the stream, and the loop delivers the next message to it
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
  Stream &stream = server.streams.at(1);
  for (const std::string &m : batch) stream.on_message(server, m);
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
