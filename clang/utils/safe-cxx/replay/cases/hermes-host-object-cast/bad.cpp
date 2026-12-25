// project: Hermes
// ref: https://github.com/facebook/hermes/commit/fe52854cdf6725c2eaa9e125995da76e6ceb27da
// cause: CVE-2020-1911: the property was found on a host object in the prototype chain and the receiver is cast to a host object instead
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct JSObject {
  virtual ~JSObject() = default;
  bool host = false;
  int own = 1;
};
struct HostObject : JSObject {
  std::vector<std::string> values;
  std::size_t get(std::size_t id) const { return values.at(id).size(); }
};

std::size_t get_computed(const JSObject &self, const JSObject &prototype, std::size_t id) {
  // The property is not an own property of 'self', so it was found on the prototype.
  if (!prototype.host) return 0;
  return static_cast<const HostObject &>(self).get(id);
}

int main() {
  auto host = std::make_unique<HostObject>();
  host->host = true;
  host->values.push_back(std::string("host value"));
  auto object = std::make_unique<JSObject>();
  std::printf("%zu\n", get_computed(*object, *host, 0));
}
