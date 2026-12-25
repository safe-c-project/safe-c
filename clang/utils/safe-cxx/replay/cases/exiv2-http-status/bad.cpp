// project: Exiv2
// ref: https://github.com/Exiv2/exiv2/pull/815
// cause: CVE-2019-13114: a response without a space has no status field, and the null result of the search is used
#include <cstdio>
#include <memory>
#include <string>

// The text after the first space, or null when there is no space.
std::unique_ptr<const std::string> _Nullable after_space(const std::string &response) {
  const std::size_t at = response.find(' ');
  if (at == std::string::npos) return nullptr;
  return std::make_unique<const std::string>(response.substr(at + 1));
}

int parse_int(const std::string &text) {
  int value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') break;
    value = value * 10 + (c - '0');
  }
  return value;
}

int http_status(const std::string &response) {
  if (response.find("\r\n\r\n") == std::string::npos) return -1;
  std::unique_ptr<const std::string> first_space = after_space(response);
  return parse_int(*first_space);
}

int main() {
  std::printf("%d\n", http_status(std::string("HTTP/1.0 200 OK\r\n\r\nbody")));
  std::printf("%d\n", http_status(std::string("HTTP/1.0\r\n\r\nbody")));
}
