// project: Squid
// ref: https://github.com/squid-cache/squid/pull/275
// cause: CVE-2019-18676: the parts of a URL are copied into fixed arrays until a separator is found, whatever their length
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
  std::array<char, 256> host = {};
  std::size_t n = 0;
  while (at < text.size() && text[at] != '/' && text[at] != ':') host[n++] = text[at++];
  for (std::size_t i = 0; i < n; i++) url.host.push_back(host[i]);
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
