// project: Squid
// ref: https://github.com/squid-cache/squid/pull/275
// fix: CVE-2019-18676: parse with a tokenizer that has no fixed size
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

struct Url {
  std::string scheme;
  std::string host;
};

std::optional<Url> parse_url(const std::string &text) {
  Url url;
  std::size_t at = text.find("://");
  if (at == std::string::npos) return std::nullopt;
  url.scheme = text.substr(0, at);
  at += 3;
  const std::size_t end = text.find_first_of("/:", at);
  url.host = end == std::string::npos ? text.substr(at) : text.substr(at, end - at);
  if (url.host.empty()) return std::nullopt;
  return url;
}

int main() {
  std::optional<Url> url = parse_url(std::string("http://example.org/index.html"));
  std::printf("%zu\n", url ? url->host.size() : 0);
  std::string crafted = std::string("http://");
  crafted += std::string(700, 'a');
  crafted += "/";
  std::optional<Url> large = parse_url(crafted);
  std::printf("%zu\n", large ? large->host.size() : 0);
}
