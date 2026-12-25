// project: Icinga 2
// ref: https://github.com/Icinga/icinga2/pull/6104
// cause: CVE-2018-6534: a cluster message names an object that does not exist, and the handler uses the null result
#include <cstdio>
#include <map>
#include <memory>
#include <string>

struct Checkable {
  std::string name;
};

struct Message {
  std::string host;
  int state = 0;
};

class ConfigRegistry {
public:
  void add(const std::string &name) {
    Checkable host;
    host.name = name;
    hosts[name] = std::make_shared<const Checkable>(host);
  }
  std::shared_ptr<const Checkable> _Nullable find(const std::string &name) const {
    if (!hosts.contains(name)) return nullptr;
    return hosts.at(name);
  }

private:
  std::map<std::string, std::shared_ptr<const Checkable>> hosts;
};

int process_check_result(const ConfigRegistry &registry, const Message &message) {
  std::shared_ptr<const Checkable> host = registry.find(message.host);
  std::printf("%s: state %d\n", host->name.c_str(), message.state);
  return message.state;
}

int main() {
  ConfigRegistry registry;
  registry.add(std::string("web-1"));
  std::printf("%d\n", process_check_result(registry, Message{std::string("web-1"), 2}));
  std::printf("%d\n", process_check_result(registry, Message{std::string("web-9"), 2}));
}
