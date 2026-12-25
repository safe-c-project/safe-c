// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-fp35-g349-h66f
// fix: own the attribute values
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

struct Config {
  std::vector<std::string> attributes;
};
Config parse_config(int n) {
  Config c;
  for (int i = 0; i < n; ++i) c.attributes.push_back(std::string("SameSite=Strict; attribute-number-") + std::to_string(i));
  return c;
}

using Attributes = std::vector<std::string>;

Attributes make_hash_policy(const Config &config) {
  Attributes out;
  for (const std::string &a : config.attributes) out.push_back(a);
  return out;
}

int main() {
  Attributes policy = make_hash_policy(parse_config(3));
  std::string cookie("session=1");
  for (const auto &a : policy) {
    cookie += "; ";
    for (char c : a) cookie.push_back(c);
  }
  std::printf("%s\n", cookie.c_str());
}
