// project: ZNC
// ref: https://github.com/znc/znc/commit/2390ad111bde16a78c98ac44572090b33c3bd2d8
// cause: CVE-2020-13775: a client that is not attached to a network sends a message, and the null network is asked about the channel
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

struct Network {
  std::set<std::string> channels;
  bool is_channel(const std::string &name) const { return channels.contains(name); }
};

class Client {
public:
  explicit Client(bool self) : has_self_message(self) {}
  void attach(const Network &n) { network = std::make_unique<const Network>(n); }

  bool echo(const std::string &target) const {
    return network->is_channel(target) || has_self_message;
  }

private:
  bool has_self_message = false;
  std::unique_ptr<const Network> _Nullable network;
};

int main() {
  Network libera;
  libera.channels.insert(std::string("#znc"));
  std::vector<Client> clients;
  clients.push_back(Client(false));
  clients.push_back(Client(true));
  clients.at(0).attach(libera);
  int echoed = 0;
  for (const Client &c : clients) echoed += c.echo(std::string("#znc"));
  std::printf("%d\n", echoed);
}
