// project: Envoy
// ref: https://github.com/envoyproxy/envoy/security/advisories/GHSA-gcxr-6vrp-wff3
// fix: take the header again after setting the body
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using Headers = std::vector<std::pair<std::string, std::string>>;
struct Response {
  std::optional<Headers> headers;
  std::string body;
  std::size_t limit = 32;

  void set_body(std::string b) {
    if (b.size() > limit) {
      Headers local_reply;
      local_reply.push_back({std::string(":status"), std::string("500")});
      headers.emplace(local_reply);
      body = std::string("local reply");
      return;
    }
    body = std::move(b);
  }
};

void run_script(Response &response) {
  if (!response.headers) return;
  response.set_body(std::string(100, 'x'));
  if (!response.headers) return;
  const std::string &value = response.headers->at(0).second;
  std::printf("%s\n", value.c_str());
}

int main() {
  Response r;
  Headers h;
  h.push_back({std::string("content-type-with-a-long-name"), std::string("text/plain; charset=utf-8; more")});
  r.headers = h;
  run_script(r);
  std::printf("%s\n", r.body.c_str());
}
