// project: Ceph
// ref: https://github.com/ceph/ceph/pull/20488
// cause: CVE-2018-7262: a malformed request leaves a header without a name or value, and the null is made into a string
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Header {
  std::unique_ptr<const std::string> _Nullable name;
  std::unique_ptr<const std::string> _Nullable value;
};
using Environment = std::map<std::string, std::string>;

std::optional<Environment> init_env(const std::vector<Header> &headers) {
  Environment env;
  for (const Header &header : headers) {
    if (*header.name == "content-length") {
      env[std::string("CONTENT_LENGTH")] = *header.value;
      continue;
    }
    std::string key = std::string("HTTP_");
    key += *header.name;
    env[key] = *header.value;
  }
  return env;
}

int main() {
  std::vector<Header> headers(2);
  headers[0].name = std::make_unique<const std::string>(std::string("host"));
  headers[0].value = std::make_unique<const std::string>(std::string("example.org"));
  headers[1].name = std::make_unique<const std::string>(std::string("no-colon-on-this-line"));
  std::optional<Environment> env = init_env(headers);
  std::printf("%zu\n", env ? env->size() : 0);
}
